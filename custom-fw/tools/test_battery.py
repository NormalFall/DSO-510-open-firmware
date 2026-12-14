#!/usr/bin/env python3
"""Hardware test for the DSO-510 battery reader (and the console around it).

Talks to the firmware over the USB CDC console and checks the `battery`
command against the values the firmware is supposed to report, that the
`house` task really refreshes the sample once per second, and that
`info` / `selftest` / `tasks` agree.  Read-only for the scope (no flash
writes), except for the optional --flash step which uses tools/update.py.

Usage:
  python3 tools/test_battery.py --port auto                 # test only
  python3 tools/test_battery.py --port auto --flash build/dso510-custom.bin
  python3 tools/test_battery.py --port auto --expect absent # pre-flash build
"""

import argparse
import glob
import os
import re
import subprocess
import sys
import time

import serial

HERE = os.path.dirname(os.path.abspath(__file__))
USB_VID = "2e3c"
USB_PID = "5740"

# Mirrors battery_percent() in src/dso510/battery.c (stock capacity table).
PERCENT_TABLE = [
    (4060, 100), (3980, 90), (3920, 80), (3870, 70), (3820, 60),
    (3790, 50), (3770, 40), (3740, 30), (3680, 15),
]

# While the charger is attached the pack reads above its rest voltage, so the
# firmware computes capacity from the rest estimate (pack - offset).  The
# offset is whatever BATTERY_CHARGER_OFFSET_MV says; read it from `battery`
# instead of duplicating it here.
OFFSET_RE = re.compile(r"charger offset (\d+) mV")

BATTERY_RE = re.compile(
    r"battery\s*:\s*raw=(\d+)\s+adc=(\d+) mV\s+pack=(\d+) mV")
REST_RE = re.compile(r"rest\s*:\s*(\d+) mV")
RANGE_RE = re.compile(
    r"range\s*:\s*raw (\d+)\.\.(\d+) -> pack (\d+)\.\.(\d+) mV")
CAPACITY_RE = re.compile(
    r"capacity\s*:\s*(\d+)%\s+\(sampled (\d+) ms ago\)")
CHARGER_RE = re.compile(r"charger\s*:\s*(yes|no)")
SCALE_RE = re.compile(r"scale\s*:\s*(\d+) mV full scale")
BOOT_MARK = "DSO-510 custom firmware"

# The console prints its prompt as "\r\n> ".  Matching a bare ">" is not
# enough: command output contains arrows and angle brackets (the banner's
# "-> PLL 240 MHz", help's "update <len> <crc32>" and "test key <n>"), so an
# unanchored match stops in the middle of a response and leaves the rest in
# the ring, corrupting every following command.
PROMPT = re.compile(rb"(?:\r\n|\A)> ")

FAULTS = ("RTOS ASSERT", "STACK OVERFLOW", "MALLOC FAILED", "HardFault")


def percent_from_mv(mv):
    for threshold, pct in PERCENT_TABLE:
        if mv > threshold:
            return pct
    return 5


def rest_mv(pack, charging, offset):
    """Pack voltage with the charger's lift removed (see dso510.h)."""
    return max(0, pack - (offset if charging else 0))


def pack_mv(raw, fullscale):
    return (raw * fullscale + 2047) // 4095


def adc_mv(raw):
    return (raw * 3300 + 2047) // 4095


def find_ports():
    """Return ttyACM ports whose USB ID is the DSO-510 CDC (2e3c:5740)."""
    ports = []
    for tty in sorted(glob.glob("/dev/ttyACM*")):
        name = os.path.basename(tty)
        usbdev = os.path.realpath(f"/sys/class/tty/{name}/device/..")
        try:
            with open(os.path.join(usbdev, "idVendor")) as f:
                vid = f.read().strip()
            with open(os.path.join(usbdev, "idProduct")) as f:
                pid = f.read().strip()
        except OSError:
            continue
        if vid == USB_VID and pid == USB_PID:
            ports.append(tty)
    # Prefer the lowest device number so the choice is deterministic.
    ports.sort(key=lambda p: int(re.sub(r"\D", "", p) or 0))
    return ports


class Console:
    def __init__(self, port, baud, verbose=False):
        self.ser = serial.Serial(port, baud, timeout=0.05)
        self.verbose = verbose
        self.ser.reset_input_buffer()

    def close(self):
        self.ser.close()

    def _read_until(self, needle, timeout):
        pat = (needle if hasattr(needle, "search")
               else re.compile(re.escape(needle)))
        deadline = time.time() + timeout
        buf = bytearray()
        while time.time() < deadline:
            try:
                chunk = self.ser.read(256)
            except serial.SerialException:
                return bytes(buf), False
            if chunk:
                buf.extend(chunk)
                if pat.search(buf):
                    return bytes(buf), True
            else:
                time.sleep(0.01)
        return bytes(buf), False

    def sync(self, timeout=3.0):
        """Drain pending output and prove the console answers a command."""
        buf, _ = self._read_until(PROMPT, timeout)
        text, answered = self.cmd("help", timeout=3.0, expect=r"commands:",
                                  attempts=2)
        return (buf.decode(errors="replace") + text), answered

    def cmd(self, line, timeout=5.0, expect=None, attempts=3):
        """Send a command and return its output.

        The CDC ring can drop or delay the first exchange after an update, so
        retry until the response looks like the answer to *this* command.
        """
        text = ""
        for _ in range(max(1, attempts)):
            self.ser.write(line.encode() + b"\r")
            out, _ = self._read_until(PROMPT, timeout)
            text += out.decode(errors="replace")
            if expect is None or re.search(expect, text):
                if self.verbose:
                    print(f"----- {line}\n{text}")
                return text, True
            time.sleep(0.2)
        if self.verbose:
            print(f"----- {line} (no result)\n{text}")
        return text, False


def wait_for_console(timeout=25.0, baud=115200):
    """Poll the USB CDC ports until the firmware answers a command."""
    deadline = time.time() + timeout
    while time.time() < deadline:
        for port in find_ports():
            try:
                con = Console(port, baud)
            except serial.SerialException:
                continue
            # Collect boot output that is still streaming (banner + the boot
            # battery sample), then require a real answer from the console.
            boot, _ = con._read_until(PROMPT, 0.5)
            text, ok = con.cmd("help", timeout=2.0, expect=r"commands:",
                               attempts=1)
            if ok:
                return con, port, boot.decode(errors="replace") + text
            con.close()
        time.sleep(0.5)
    return None, None, ""


def run_checks(con, args, banner):
    results = []

    def check(name, ok, detail=""):
        ok = bool(ok)
        results.append((name, ok))
        line = f"{'PASS' if ok else 'FAIL'} {name}"
        if detail:
            line += f"  [{detail}]"
        print(line)
        return ok

    faults = [f for f in FAULTS if f in banner]
    check("no RTOS fault during boot", not faults, ",".join(faults))
    if BOOT_MARK in banner:
        check("boot banner reports a battery sample", "battery:" in banner)

    help_out, _ = con.cmd("help", expect=r"commands:")
    has_cmd = "battery" in help_out
    if args.expect == "absent":
        check("battery command absent (pre-flash build)", not has_cmd)
        return results
    check("help lists battery", has_cmd)

    # --- repeated battery samples over ~2.5 s ----------------------------
    samples = []
    for i in range(max(1, args.samples)):
        # `expect` makes the reader retry if a spontaneous key event (the
        # console prints one per press) ends the response early.
        out, ok = con.cmd("battery", expect=r"charger offset")
        faults = [f for f in FAULTS if f in out]
        check(f"sample {i + 1}: no console fault", not faults, ",".join(faults))
        if not ok or "no sample yet" in out:
            check(f"sample {i + 1}: firmware has a battery sample", False,
                  "no sample yet")
            continue
        m = BATTERY_RE.search(out)
        rest_re = REST_RE.search(out)
        r = RANGE_RE.search(out)
        c = CAPACITY_RE.search(out)
        ch = CHARGER_RE.search(out)
        sc = SCALE_RE.search(out)
        off = OFFSET_RE.search(out)
        if not (m and rest_re and r and c and ch and sc and off):
            check(f"sample {i + 1}: output parses", False, out.strip()[:90])
            continue
        raw = int(m.group(1))
        adc = int(m.group(2))
        pack = int(m.group(3))
        printed_rest = int(rest_re.group(1))
        rmin = int(r.group(1))
        rmax = int(r.group(2))
        pmin = int(r.group(3))
        pmax = int(r.group(4))
        pct = int(c.group(1))
        age = int(c.group(2))
        fullscale = int(sc.group(1))
        offset = int(off.group(1))
        charging = ch.group(1) == "yes"
        rest = rest_mv(pack, charging, offset)
        samples.append(dict(raw=raw, adc=adc, pack=pack, pct=pct, age=age,
                            fullscale=fullscale, charger=ch.group(1),
                            offset=offset, rest=rest, raw_min=rmin,
                            raw_max=rmax))

        check(f"sample {i + 1}: raw in 12-bit range", 0 <= raw <= 4095, str(raw))
        check(f"sample {i + 1}: adc mV matches raw", adc == adc_mv(raw),
              f"{adc} vs {adc_mv(raw)}")
        check(f"sample {i + 1}: pack mV matches raw & scale",
              pack == pack_mv(raw, fullscale),
              f"{pack} vs {pack_mv(raw, fullscale)}")
        check(f"sample {i + 1}: charger offset is plausible",
              0 <= offset <= 500, f"{offset} mV")
        check(f"sample {i + 1}: rest estimate matches charger state",
              printed_rest == rest,
              f"{printed_rest} vs {rest} (charger {ch.group(1)}, "
              f"offset {offset} mV)")
        check(f"sample {i + 1}: capacity from rest voltage, not pack",
              pct == percent_from_mv(rest), f"{pct}% at rest {rest} mV")
        check(f"sample {i + 1}: pack looks like a 1S Li-ion",
              2500 <= pack <= 4300, f"{pack} mV")
        check(f"sample {i + 1}: sample is fresh", age <= args.max_age,
              f"{age} ms")
        check(f"sample {i + 1}: min/max bracket the reading",
              rmin <= raw <= rmax and pmin == pack_mv(rmin, fullscale) and
              pmax == pack_mv(rmax, fullscale),
              f"raw {rmin}..{rmax}")
        if i + 1 < args.samples:
            time.sleep(args.interval)

    if samples:
        raws = [s["raw"] for s in samples]
        spread = max(raws) - min(raws)
        check("raw is stable over time", spread <= 24, f"spread {spread}")
        check("raw is not a stuck rail",
              not all(s["raw"] in (0, 4095) for s in samples), f"raw {raws[0]}")
        s = samples[0]
        print(f"\nreading: raw={s['raw']} adc={s['adc']} mV "
              f"pack={s['pack']} mV rest={s['rest']} mV cap={s['pct']}% "
              f"charger={s['charger']} fullscale={s['fullscale']} mV "
              f"offset={s['offset']} mV\n")
    # --- info ------------------------------------------------------------
    info, _ = con.cmd("info", expect=r"battery  :")
    check("info has a battery line", "battery  :" in info)
    if samples:
        check("info agrees with `battery`",
              f"raw {samples[-1]['raw']}" in info and
              f"{samples[-1]['pack']} mV" in info)
    check("DMA path still running", "dma      : running" in info)

    # --- selftest --------------------------------------------------------
    st, _ = con.cmd("selftest", expect=r"batt table")
    check("selftest has a battery line", "battery     :" in st)
    check("selftest capacity table PASS", "batt table  : PASS" in st)
    check("selftest clock PASS", "clock       : PASS" in st)
    check("selftest spi flash PASS", "spi flash   : PASS" in st)

    # --- tasks -----------------------------------------------------------
    tasks, _ = con.cmd("tasks", expect=r"house")
    check("tasks lists house", re.search(r"^house\s", tasks, re.M) is not None)
    check("tasks lists all 5 tasks",
          len(re.findall(r"^(console|scope|house|gui|IDLE)\s", tasks, re.M)) == 5)
    m = re.search(r"^house\s+\S+\s+\d+\s+(\d+)", tasks, re.M)
    check("house stack has headroom", m is not None and int(m.group(1)) > 64,
          f"{m.group(1)} words free" if m else "not found")
    return results


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", default="auto",
                    help="serial port, or 'auto' to scan for 2e3c:5740")
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--expect", choices=("present", "absent"), default="present",
                    help="'absent' asserts the battery command does not exist")
    ap.add_argument("--flash", metavar="IMAGE",
                    help="flash IMAGE with tools/update.py first, then test")
    ap.add_argument("--samples", type=int, default=3,
                    help="battery samples taken over time (default 3)")
    ap.add_argument("--interval", type=float, default=1.2,
                    help="seconds between samples (default 1.2)")
    ap.add_argument("--max-age", type=int, default=1500,
                    help="max accepted sample age in ms (default 1500)")
    ap.add_argument("--verbose", action="store_true")
    args = ap.parse_args()

    port = args.port
    if port == "auto":
        ports = find_ports()
        if not ports:
            print("FAIL no USB CDC device 2e3c:5740 found", file=sys.stderr)
            return 2
        if len(ports) > 1:
            print(f"note: {len(ports)} matching ports, using {ports[0]}",
                  file=sys.stderr)
        port = ports[0]
    print(f"port : {port}")

    con = None
    if args.flash:
        con = Console(port, args.baud, args.verbose)
        con.sync()
        con.close()
        print(f"flash: {args.flash}")
        rc = subprocess.call([sys.executable, os.path.join(HERE, "update.py"),
                              "--port", port, args.flash])
        if rc != 0:
            print("FAIL update.py rejected the image", file=sys.stderr)
            return 2
        con, port, banner = wait_for_console()
        if con is None:
            print("FAIL device did not re-enumerate after the update",
                  file=sys.stderr)
            return 2
        print(f"port : {port} (re-enumerated)")
    else:
        try:
            con = Console(port, args.baud, args.verbose)
        except serial.SerialException as exc:
            print(f"FAIL cannot open {port}: {exc}", file=sys.stderr)
            return 2
        banner, ok = con.sync()
        if not ok:
            print(f"FAIL no console response on {port}", file=sys.stderr)
            con.close()
            return 2

    try:
        results = run_checks(con, args, banner)
    finally:
        con.close()

    failed = [name for name, ok in results if not ok]
    print(f"\n{len(results) - len(failed)}/{len(results)} checks passed")
    if failed:
        print("failed: " + ", ".join(failed))
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
