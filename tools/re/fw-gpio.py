#!/usr/bin/env python3
"""Recover gpio_init() calls from the DSO-510 image.

The firmware was built with byte-sized enums, so gpio_init_type is:

    offset 0  uint32  gpio_pins
    offset 4  uint8   gpio_out_type   (0 push-pull, 4 open-drain)
    offset 5  uint8   gpio_pull       (4 none, 0x18 up, 0x28 down)
    offset 6  uint8   gpio_mode       (0 input, 0x10 output, 8 mux, 3 analog)
    offset 7  uint8   gpio_drive      (1 stronger, 2 moderate)

This script linearly disassembles the image, finds every call to gpio_init
(0x08025fa8) and symbolically evaluates the preceding basic block to recover
the port, pin mask and the gpio_init_type fields.
"""

import os
import struct
import sys

from capstone import Cs, CS_ARCH_ARM, CS_MODE_THUMB, CS_MODE_LITTLE_ENDIAN
from capstone.arm import (
    ARM_OP_REG, ARM_OP_IMM, ARM_OP_MEM, ARM_INS_MOV, ARM_INS_MOVW,
    ARM_INS_MOVT, ARM_INS_ADD, ARM_INS_SUB, ARM_INS_ORR, ARM_INS_AND,
    ARM_INS_BIC, ARM_INS_LDR, ARM_INS_STR, ARM_INS_STRB, ARM_INS_STRH,
    ARM_INS_LDRB, ARM_INS_LDRH, ARM_INS_STRD, ARM_INS_PUSH, ARM_INS_POP,
    ARM_INS_B, ARM_INS_BL, ARM_INS_BLX, ARM_INS_BX, ARM_INS_CBZ, ARM_INS_CBNZ,
    ARM_INS_IT, ARM_REG_SP, ARM_REG_PC,
)

DEFAULT_FW = "firmware/stock/APP_DSO-510_V2.0.5_250114.bin"
BASE = 0x08007000
GPIO_INIT = 0x08025FA8

PORTS = {
    0x40010800: "GPIOA",
    0x40010C00: "GPIOB",
    0x40011000: "GPIOC",
    0x40011400: "GPIOD",
    0x40011800: "GPIOE",
}

OUT_TYPE = {0: "push-pull", 4: "open-drain"}
PULL = {4: "none", 0x18: "up", 0x28: "down"}
MODE = {0: "input", 0x10: "output", 8: "mux", 3: "analog"}
DRIVE = {1: "strong", 2: "moderate"}

BRANCHES = {ARM_INS_B, ARM_INS_BX, ARM_INS_CBZ, ARM_INS_CBNZ}

# The forward evaluator below stops at the current basic block.  A few calls in
# main load the port from a register that was set before a conditional branch;
# these ports were resolved manually from the surrounding disassembly.
# A couple of calls build the struct in a block that the simple evaluator
# cannot follow.  (pin, mode, out_type, pull, drive)
FIELD_OVERRIDES = {
    0x0802A6CE: (0x0100, 0x08, 0x00, 0x04, 0x01),
}

PORT_OVERRIDES = {
    0x0802A57C: 0x40011800,  # GPIOE, pin 6 (r9 = [sp,#12])
    0x0802A588: 0x40011800,  # GPIOE, pin 5
    0x0802A594: 0x40011800,  # GPIOE, pin 4
    0x0802A6CE: 0x40010C00,  # GPIOB, pin 8 (fp = GPIOA + 0x400)
    0x0802A6E4: 0x40010C00,  # GPIOB, pins 0..7 (ADC data bus)
    0x0802AA2C: 0x40011400,  # GPIOD, pin 2
    0x0802AA7A: 0x40011400,  # GPIOD, pin 13
    0x0802AA88: 0x40010C00,  # GPIOB, pin 15
    0x0802AA96: 0x40010C00,  # GPIOB, pin 14
    0x0802AAA0: 0x40010C00,  # GPIOB, pin 13
}


def reg_name(insn, op):
    return insn.reg_name(op.reg)


def get_insns(data):
    md = Cs(CS_ARCH_ARM, CS_MODE_THUMB | CS_MODE_LITTLE_ENDIAN)
    md.detail = True
    md.skipdata = True
    return list(md.disasm(data, BASE))


def is_branch(insn):
    return insn.id in BRANCHES or insn.mnemonic.startswith("ret")


def eval_block(insns, idx):
    """Evaluate the basic block ending at insns[idx] (the gpio_init call)."""
    start = idx
    while start > 0:
        prev = insns[start - 1]
        if is_branch(prev):
            break
        start -= 1
    # Include one branch target block? no: a call is preceded by straight code.

    regs = {}
    regs["sp"] = ("sp", 0)
    mem = {}          # (base, off) -> bytearray-like dict byte->value
    sp_off = 0

    def get(r):
        return regs.get(r)

    def setv(r, v):
        regs[r] = v

    def store(addr, size, value):
        if not (isinstance(addr, tuple) and addr[0] == "sp"):
            return
        off = addr[1]
        for i in range(size):
            if isinstance(value, int):
                mem[off + i] = (value >> (8 * i)) & 0xFF
            else:
                mem[off + i] = None

    for i in range(start, idx + 1):
        ins = insns[i]
        ops = ins.operands
        # Skip IT prefixes: they do not alter values.
        if ins.id == ARM_INS_IT:
            continue
        try:
            if ins.id in (ARM_INS_MOV, ARM_INS_MOVW, ARM_INS_MOVT):
                if len(ops) >= 2 and ops[0].type == ARM_OP_REG:
                    dst = reg_name(ins, ops[0])
                    if ins.id == ARM_INS_MOVW and ops[1].type == ARM_OP_IMM:
                        setv(dst, ops[1].imm & 0xFFFF)
                    elif ins.id == ARM_INS_MOVT and ops[1].type == ARM_OP_IMM:
                        old = get(dst)
                        base = old if isinstance(old, int) else 0
                        setv(dst, (base & 0xFFFF) | ((ops[1].imm & 0xFFFF) << 16))
                    elif ops[1].type == ARM_OP_IMM:
                        setv(dst, ops[1].imm)
                    elif ops[1].type == ARM_OP_REG:
                        setv(dst, get(reg_name(ins, ops[1])))
                    else:
                        setv(dst, None)
            elif ins.id in (ARM_INS_ADD, ARM_INS_SUB, ARM_INS_ORR,
                            ARM_INS_AND, ARM_INS_BIC):
                if len(ops) >= 3 and ops[0].type == ARM_OP_REG:
                    dst = reg_name(ins, ops[0])
                    a = get(reg_name(ins, ops[1]))
                    if ops[2].type == ARM_OP_IMM:
                        b = ops[2].imm
                    elif ops[2].type == ARM_OP_REG:
                        b = get(reg_name(ins, ops[2]))
                    else:
                        b = None
                    if ins.id == ARM_INS_ADD:
                        if isinstance(a, tuple) and isinstance(b, int):
                            v = (a[0], a[1] + b)
                        elif isinstance(a, int) and isinstance(b, int):
                            v = a + b
                        else:
                            v = None
                    elif ins.id == ARM_INS_SUB:
                        if isinstance(a, tuple) and isinstance(b, int):
                            v = (a[0], a[1] - b)
                        elif isinstance(a, int) and isinstance(b, int):
                            v = a - b
                        else:
                            v = None
                    elif ins.id == ARM_INS_ORR:
                        v = (a | b) if isinstance(a, int) and isinstance(b, int) else None
                    elif ins.id == ARM_INS_AND:
                        v = (a & b) if isinstance(a, int) and isinstance(b, int) else None
                    else:
                        v = (a & ~b) if isinstance(a, int) and isinstance(b, int) else None
                    setv(dst, v)
                    if dst == "sp" and isinstance(v, tuple) and v[0] == "sp":
                        sp_off = v[1]
            elif ins.id == ARM_INS_LDR:
                if len(ops) >= 2 and ops[0].type == ARM_OP_REG and ops[1].type == ARM_OP_MEM:
                    dst = reg_name(ins, ops[0])
                    m = ops[1].mem
                    base = reg_name(ins, ops[1])
                    off = m.disp if m.disp else 0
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
                            key = bv[1] + off
                            b = mem.get(key)
                            setv(dst, b if b is not None else None)
                        else:
                            setv(dst, None)
            elif ins.id == ARM_INS_STRD:
                if len(ops) >= 3 and ops[2].type == ARM_OP_MEM:
                    m = ops[2].mem
                    base = reg_name(ins, ops[2])
                    off = m.disp if m.disp else 0
                    bv = get(base)
                    addr = None
                    if isinstance(bv, tuple) and bv[0] == "sp":
                        addr = ("sp", bv[1] + off)
                    v1 = get(reg_name(ins, ops[0]))
                    v2 = get(reg_name(ins, ops[1]))
                    store(addr, 4, v1)
                    if isinstance(addr, tuple):
                        store(("sp", addr[1] + 4), 4, v2)
            elif ins.id in (ARM_INS_STR, ARM_INS_STRB, ARM_INS_STRH):
                if len(ops) >= 2 and ops[1].type == ARM_OP_MEM:
                    m = ops[1].mem
                    base = reg_name(ins, ops[1])
                    off = m.disp if m.disp else 0
                    bv = get(base)
                    addr = None
                    if isinstance(bv, tuple) and bv[0] == "sp":
                        addr = ("sp", bv[1] + off)
                    size = 1 if ins.id == ARM_INS_STRB else (2 if ins.id == ARM_INS_STRH else 4)
                    v = get(reg_name(ins, ops[0]))
                    store(addr, size, v)
        except Exception:
            pass

    # Resolve the call arguments at idx.
    r0 = regs.get("r0")
    r1 = regs.get("r1")
    fields = {}
    if isinstance(r1, tuple) and r1[0] == "sp":
        base_off = r1[1]
        for k in range(8):
            fields[k] = mem.get(base_off + k)
    return r0, fields


def main():
    fw = sys.argv[1] if len(sys.argv) > 1 else os.environ.get("FW", DEFAULT_FW)
    data = open(fw, "rb").read()
    insns = get_insns(data)

    rows = []
    for i, ins in enumerate(insns):
        if ins.id not in (ARM_INS_BL, ARM_INS_BLX):
            continue
        if not ins.operands or ins.operands[0].type != ARM_OP_IMM:
            continue
        if ins.operands[0].imm != GPIO_INIT:
            continue
        r0, f = eval_block(insns, i)
        if ins.address in PORT_OVERRIDES:
            r0 = PORT_OVERRIDES[ins.address]
        if ins.address in FIELD_OVERRIDES:
            pin, mode, out_type, pull, drive = FIELD_OVERRIDES[ins.address]
            f = {0: pin & 0xFF, 1: (pin >> 8) & 0xFF, 2: 0, 3: 0,
                 4: out_type, 5: pull, 6: mode, 7: drive}
        port = PORTS.get(r0, f"0x{r0:08x}" if isinstance(r0, int) else "?")
        pin = 0
        for k in range(4):
            if isinstance(f.get(k), int):
                pin |= f[k] << (8 * k)
        out_type = f.get(4)
        pull = f.get(5)
        mode = f.get(6)
        drive = f.get(7)
        rows.append((ins.address, port, pin, mode, out_type, pull, drive, r0))

    print(f"gpio_init calls: {len(rows)}")
    print(f"{'call':>10}  {'port':<6} {'pins':<18} {'mode':<7} {'out':<11} {'pull':<6} {'drive':<9}")
    for call, port, pin, mode, out_type, pull, drive, r0 in rows:
        pins = ",".join(str(b) for b in range(16) if pin & (1 << b)) or f"0x{pin:x}"
        m = MODE.get(mode, repr(mode))
        o = OUT_TYPE.get(out_type, repr(out_type))
        p = PULL.get(pull, repr(pull))
        d = DRIVE.get(drive, repr(drive))
        print(f"{call:#010x}  {port:<6} {pins:<18} {m:<7} {o:<11} {p:<6} {d:<9}")

    print()
    print("By port/pin:")
    by = {}
    for call, port, pin, mode, out_type, pull, drive, r0 in rows:
        for b in range(16):
            if pin & (1 << b):
                by.setdefault((port, b), []).append(
                    (MODE.get(mode, repr(mode)), PULL.get(pull, repr(pull)),
                     OUT_TYPE.get(out_type, repr(out_type)), call))
    for (port, b) in sorted(by, key=lambda x: (x[0], x[1])):
        entries = by[(port, b)]
        desc = "; ".join(f"{m}/{p}/{o} @{c:#x}" for m, p, o, c in entries)
        print(f"  {port}{b:<2}: {desc}")


if __name__ == "__main__":
    raise SystemExit(main())
