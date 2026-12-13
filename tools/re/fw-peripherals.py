#!/usr/bin/env python3
"""Recover peripheral register accesses from the DSO-510 application image.

The script linearly disassembles the image at 0x08007000, then walks every
function recovered by Ghidra with a small forward symbolic evaluator.  Register
base addresses and immediate values are tracked so that loads/stores to
peripheral registers can be named via the vendored AT32F403A SVD.

Outputs:
  * a per-peripheral summary on stdout
  * a detailed access list with --detail <file>
"""

import argparse
import bisect
import collections
import os
import re
import struct
import sys

from capstone import Cs, CS_ARCH_ARM, CS_MODE_THUMB, CS_MODE_LITTLE_ENDIAN
from capstone.arm import *
from cmsis_svd.parser import SVDParser

BASE = 0x08007000
DEFAULT_FW = "firmware/stock/APP_DSO-510_V2.0.5_250114.bin"
DEFAULT_SVD = "vendor/at32f403a/AT32F403Axx_v2.svd"

# External XMC windows (LCD 8080 bus and FPGA/ADC interface).
XMC_WINDOWS = [
    (0x60000000, 0x61000000, "XMC_BANK1"),
    (0x64000000, 0x65000000, "XMC_BANK2"),
]

PERIPH_RANGES = [
    (0x40000000, 0x40040000),
    (0xA0000000, 0xA0001000),
    (0xE000E000, 0xE000F000),
]


def in_periph(addr):
    for lo, hi in PERIPH_RANGES:
        if lo <= addr < hi:
            return True
    for lo, hi, _ in XMC_WINDOWS:
        if lo <= addr < hi:
            return True
    return False


class RegMap:
    def __init__(self, svd_path):
        dev = SVDParser.for_xml_file(svd_path).get_device()
        self.entries = []   # (addr, end, per, reg)
        self.by_addr = {}
        for per in dev.peripherals:
            for r in per.registers:
                addr = per.base_address + r.address_offset
                size = (r.size or 32) // 8
                key = (per.name, r.name)
                if addr in self.by_addr:
                    # Alias (e.g. TMR CM1_OUTPUT / CM1_INPUT): keep both names.
                    old = self.by_addr[addr]
                    if r.name not in old:
                        self.by_addr[addr] = old + "/" + r.name
                else:
                    self.by_addr[addr] = r.name
                    self.entries.append((addr, addr + size, per.name, r.name))
        self.entries.sort()
        self.starts = [e[0] for e in self.entries]
        self.per_bases = sorted((per.base_address, per.name) for per in dev.peripherals)
        self.per_base = {per.name: per.base_address for per in dev.peripherals}

    def lookup(self, addr):
        i = bisect.bisect_right(self.starts, addr) - 1
        if i >= 0:
            a, end, per, reg = self.entries[i]
            if a <= addr < end:
                return per, reg, addr - self.per_base.get(per, a)
        for lo, hi, name in XMC_WINDOWS:
            if lo <= addr < hi:
                return name, "mmio", addr - lo
        # Core SCS registers are not part of the AT32 SVD.
        core = {
            0xE000E010: "SYST_CSR", 0xE000E014: "SYST_RVR",
            0xE000E018: "SYST_CVR", 0xE000E01C: "SYST_CALIB",
            0xE000ED00: "CPUID", 0xE000ED04: "ICSR", 0xE000ED08: "VTOR",
            0xE000ED0C: "AIRCR", 0xE000ED10: "SCR", 0xE000ED14: "CCR",
            0xE000ED20: "SHPR3", 0xE000ED88: "CPACR",
            0xE000EF34: "FPCCR",
        }
        if addr in core:
            return "SCS", core[addr], 0
        # Fall back to the nearest peripheral window so unknown register
        # offsets still get a useful peripheral name.
        for base, name in reversed(self.per_bases):
            if base <= addr < base + 0x1000:
                return name, f"UNKNOWN+{addr-base:#x}", addr - base
        return None, None, None


def load_functions(path):
    funcs = []
    if not os.path.exists(path):
        return funcs
    pat = re.compile(r"ListFuncs\.java> ([0-9a-f]{8}) +(\d+) +(.*?) \(GhidraScript\)")
    for line in open(path):
        m = pat.search(line)
        if m:
            funcs.append((int(m.group(1), 16), int(m.group(2)), m.group(3)))
    funcs.sort()
    return funcs


class Insn:
    def __init__(self, insn):
        self.insn = insn
        self.address = insn.address

    @property
    def id(self):
        return self.insn.id

    @property
    def mnemonic(self):
        return self.insn.mnemonic

    @property
    def op_str(self):
        return self.insn.op_str

    @property
    def operands(self):
        return self.insn.operands


def disassemble(data):
    md = Cs(CS_ARCH_ARM, CS_MODE_THUMB | CS_MODE_LITTLE_ENDIAN)
    md.detail = True
    md.skipdata = True
    return list(md.disasm(data, BASE))


def eval_function(insns, start, end, rmap, data, log):
    """Forward symbolic evaluation of one function.

    This is intentionally simple: it does not follow control flow.  It is good
    enough to recover the mostly straight-line peripheral setup code and
    register accesses emitted by the vendor library.
    """
    regs = {"sp": ("sp", 0)}
    mem = {}

    def get(r):
        return regs.get(r)

    def setv(r, v):
        regs[r] = v

    def store_stack(addr, size, value):
        if not (isinstance(addr, tuple) and addr[0] == "sp"):
            return
        for i in range(size):
            mem[addr[1] + i] = ((value >> (8 * i)) & 0xFF) if isinstance(value, int) else None

    for idx in range(start, end):
        ins = insns[idx]
        if ins.id == 0:
            continue
        try:
            ops = ins.operands
        except Exception:
            continue
        if ins.id == ARM_INS_IT:
            continue

        def opreg(i):
            return ins.reg_name(ops[i].reg)

        def opval(i):
            if ops[i].type == ARM_OP_IMM:
                return ops[i].imm
            if ops[i].type == ARM_OP_REG:
                return get(ins.reg_name(ops[i].reg))
            return None

        try:
            # Loads / stores.
            if ins.id in (ARM_INS_LDR, ARM_INS_LDRB, ARM_INS_LDRH):
                if len(ops) >= 2 and ops[0].type == ARM_OP_REG and ops[1].type == ARM_OP_MEM:
                    dst = opreg(0)
                    m = ops[1].mem
                    base = ins.reg_name(ops[1].reg)
                    off = m.disp if m.disp else 0
                    if m.index:
                        iv = get(ins.reg_name(m.index))
                        if isinstance(iv, int):
                            off += iv << m.scale
                    if base == "pc":
                        pc = (ins.address + 4) & ~3
                        try:
                            val = struct.unpack_from("<I", data, pc + off - BASE)[0]
                        except Exception:
                            val = None
                        setv(dst, val)
                    else:
                        bv = get(base)
                        if isinstance(bv, tuple) and bv[0] == "sp":
                            setv(dst, mem.get(bv[1] + off))
                        else:
                            setv(dst, None)
                        if isinstance(bv, int):
                            addr = bv + off
                            if in_periph(addr):
                                per, reg, roff = rmap.lookup(addr)
                                log.append((ins.address, "R", addr, per, reg, roff, None,
                                            1 if ins.id == ARM_INS_LDRB else (2 if ins.id == ARM_INS_LDRH else 4)))
            elif ins.id in (ARM_INS_STR, ARM_INS_STRB, ARM_INS_STRH, ARM_INS_STRD):
                if len(ops) >= 2 and ops[1].type == ARM_OP_MEM:
                    m = ops[1].mem
                    base = ins.reg_name(ops[1].reg)
                    off = m.disp if m.disp else 0
                    if m.index:
                        iv = get(ins.reg_name(m.index))
                        if isinstance(iv, int):
                            off += iv << m.scale
                    bv = get(base)
                    width = 1 if ins.id == ARM_INS_STRB else (2 if ins.id == ARM_INS_STRH else 4)
                    if isinstance(bv, tuple) and bv[0] == "sp":
                        store_stack(("sp", bv[1] + off), width, get(opreg(0)))
                    elif isinstance(bv, int):
                        addr = bv + off
                        if in_periph(addr):
                            per, reg, roff = rmap.lookup(addr)
                            val = get(opreg(0))
                            log.append((ins.address, "W", addr, per, reg, roff, val, width))
                        if ins.id == ARM_INS_STRD and len(ops) >= 3:
                            v2 = get(opreg(1))
                            addr2 = addr + 4
                            if in_periph(addr2):
                                per, reg, roff = rmap.lookup(addr2)
                                log.append((ins.address, "W", addr2, per, reg, roff, v2, 4))
            # mov / movw / movt
            elif ins.id in (ARM_INS_MOV, ARM_INS_MOVW, ARM_INS_MOVT):
                if len(ops) >= 2 and ops[0].type == ARM_OP_REG:
                    dst = opreg(0)
                    if ins.mnemonic == "movw" and ops[1].type == ARM_OP_IMM:
                        setv(dst, ops[1].imm & 0xFFFF)
                    elif ins.id == ARM_INS_MOVT and ops[1].type == ARM_OP_IMM:
                        old = get(dst)
                        setv(dst, ((old if isinstance(old, int) else 0) & 0xFFFF) |
                              ((ops[1].imm & 0xFFFF) << 16))
                    elif ops[1].type == ARM_OP_IMM:
                        setv(dst, ops[1].imm)
                    elif ops[1].type == ARM_OP_REG:
                        setv(dst, get(opreg(1)))
                    else:
                        setv(dst, None)
            # arithmetic
            elif ins.id in (ARM_INS_ADD, ARM_INS_SUB, ARM_INS_ORR, ARM_INS_AND,
                            ARM_INS_BIC, ARM_INS_EOR, ARM_INS_ADDW, ARM_INS_SUBW):
                if len(ops) >= 3 and ops[0].type == ARM_OP_REG:
                    dst = opreg(0)
                    a = opval(1)
                    b = opval(2)
                    # shifted register operand
                    if ops[2].type == ARM_OP_REG and ops[2].shift.type:
                        if isinstance(b, int):
                            if ops[2].shift.type == ARM_SFT_LSL:
                                b <<= ops[2].shift.value
                            elif ops[2].shift.type == ARM_SFT_LSR:
                                b >>= ops[2].shift.value
                    v = None
                    if ins.id in (ARM_INS_ADD, ARM_INS_ADDW):
                        if isinstance(a, tuple) and isinstance(b, int):
                            v = (a[0], a[1] + b)
                        elif isinstance(a, int) and isinstance(b, int):
                            v = a + b
                    elif ins.id in (ARM_INS_SUB, ARM_INS_SUBW):
                        if isinstance(a, tuple) and isinstance(b, int):
                            v = (a[0], a[1] - b)
                        elif isinstance(a, int) and isinstance(b, int):
                            v = a - b
                    elif ins.id == ARM_INS_ORR:
                        if isinstance(a, int) and isinstance(b, int):
                            v = a | b
                    elif ins.id == ARM_INS_AND:
                        if isinstance(a, int) and isinstance(b, int):
                            v = a & b
                    elif ins.id == ARM_INS_BIC:
                        if isinstance(a, int) and isinstance(b, int):
                            v = a & ~b
                    elif ins.id == ARM_INS_EOR:
                        if isinstance(a, int) and isinstance(b, int):
                            v = a ^ b
                    setv(dst, v)
            elif ins.id == ARM_INS_BFI:
                if len(ops) >= 4 and ops[0].type == ARM_OP_REG:
                    dst = opreg(0)
                    a = get(dst)
                    b = opval(1)
                    if isinstance(a, int) and isinstance(b, int):
                        lsb = ops[2].imm
                        width = ops[3].imm
                        mask = ((1 << width) - 1) << lsb
                        setv(dst, (a & ~mask) | ((b << lsb) & mask))
            elif ins.id in (ARM_INS_BL, ARM_INS_BLX):
                for r in ("r0", "r1", "r2", "r3", "r12"):
                    setv(r, None)
        except Exception:
            pass


def fmt_val(v, width):
    if isinstance(v, int):
        if width == 1:
            return f"0x{v & 0xFF:02x}"
        if width == 2:
            return f"0x{v & 0xFFFF:04x}"
        return f"0x{v & 0xFFFFFFFF:08x}"
    return "?"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--fw", default=os.environ.get("FW", DEFAULT_FW))
    ap.add_argument("--svd", default=DEFAULT_SVD)
    ap.add_argument("--functions", default="docs/notes/functions.txt")
    ap.add_argument("--detail", default=None, help="write detailed access list here")
    args = ap.parse_args()

    data = open(args.fw, "rb").read()
    rmap = RegMap(args.svd)
    funcs = load_functions(args.functions)
    if not funcs:
        funcs = [(BASE, len(data), "image")]

    insns = disassemble(data)
    # Map address -> instruction index for function starts.
    addr_to_idx = {ins.address: i for i, ins in enumerate(insns)}

    all_log = []
    for start, size, name in funcs:
        si = addr_to_idx.get(start)
        if si is None:
            continue
        ei = bisect.bisect_left([x.address for x in insns], start + size)
        log = []
        eval_function(insns, si, ei, rmap, data, log)
        for ent in log:
            all_log.append((name,) + ent)

    # Summary by peripheral.
    by_per = collections.defaultdict(list)
    for func, addr, op, absaddr, per, reg, roff, val, width in all_log:
        by_per[per].append((func, addr, op, absaddr, per, reg, roff, val, width))

    for per in sorted(by_per, key=lambda x: (x is None, x or '')):
        if per is None:
            per = 'UNMAPPED'
        rows = by_per.get(per) or by_per.get(None, [])
        rows = by_per[per]
        regs = collections.OrderedDict()
        for func, addr, op, absaddr, p, reg, roff, val, width in sorted(rows, key=lambda x: (x[5], x[1])):
            key = (reg, roff)
            if key not in regs:
                regs[key] = {"R": 0, "W": 0, "funcs": set(), "vals": [],
                             "sites": []}
            e = regs[key]
            e[op] += 1
            e["funcs"].add(func)
            if val is not None and op == "W":
                e["vals"].append(val)
            e["sites"].append((func, addr, op, val, width))
        print(f"== {per} ==")
        for (reg, roff), e in regs.items():
            vals = ""
            if e["vals"]:
                uniq = []
                for v in e["vals"]:
                    if v not in uniq:
                        uniq.append(v)
                if len(uniq) <= 6:
                    vals = "  val=" + ",".join(f"{v:#x}" for v in uniq)
                else:
                    vals = f"  vals={len(uniq)}x"
            print(f"  +{roff:03x} {reg:<20} R={e['R']:<3} W={e['W']:<3} "
                  f"funcs={','.join(sorted(e['funcs']))}{vals}")
        print()

    if args.detail:
        with open(args.detail, "w") as f:
            f.write(f"{'function':<24} {'insn':>10} {'op':>2} {'address':>10} "
                    f"{'peripheral':<12} {'register':<20} {'value':>10}\n")
            for func, addr, op, absaddr, per, reg, roff, val, width in all_log:
                f.write(f"{func:<24} {addr:#010x} {op:>2} {absaddr:#010x} "
                        f"{str(per):<12} {str(reg):<20} {fmt_val(val, width):>10}\n")
        print(f"wrote {args.detail} ({len(all_log)} accesses)")


if __name__ == "__main__":
    raise SystemExit(main())
