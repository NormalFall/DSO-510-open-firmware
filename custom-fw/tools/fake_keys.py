#!/usr/bin/env python3
"""Send fake button events to the DSO-510 over the USB CDC console.

The firmware `key` command injects synthetic press/release/chord events through
the input service, so the console, its hold policy and the test pages behave
exactly as they do for a physical press.  PWR is not injectable (PD2 is EXINT2
and power-off is a hardware path), and the tool cannot see the real buttons -
keep hands off the scope while it runs.

Usage:
  python3 tools/fake_keys.py --port auto tap OK
  python3 tools/fake_keys.py --port auto "hold RUN 2.2"
  python3 tools/fake_keys.py --port auto chord
  python3 tools/fake_keys.py --port auto --repeat 3 "tap UP"
  python3 tools/fake_keys.py --port auto --file sequence.txt

Actions (one positional argument or one line of --file; '#' starts a comment):
  tap KEY              press + release (a click)
  press KEY            press now; the tool releases it on exit unless
                       --keep-down is given
  release KEY          release a key left down by --keep-down or raw
  hold KEY SECONDS     press, wait, release (>= KEY_HOLD_MS starts a test;
                       >= KEY_LONG_MS powers the device off)
  chord [SECONDS]      MODE+OK, then release both
  wait SECONDS         pause without touching the device
  status               print `key` (debounced state, injected keys included)
  raw COMMAND          send any console command, e.g. "raw test key 8"

KEY is a name (PWR RUN UP DOWN MODE AUTO RIGHT OK LEFT) or a code 2..9.
The test-page shortcut stays `test key <n>`; this tool is for exercising the
real event path (status page, page switch, hold gestures, test holds).
"""

import argparse
import glob
import os
import re
import shlex
import sys
import time

try:
    import serial
except ImportError:  # pragma: no cover - host convenience script
    sys.exit("pyserial is required: nix shell nixpkgs#python3Packages.pyserial")


USB_VID = "2e3c"
USB_PID = "5740"

# The console prompt is "\r\n> "; a bare "> " also appears in the banner and
# in help ("test key <n>"), so anchor it to the line start.
PROMPT = re.compile(rb"(?:\r\n|\A)> ")
FAULTS = ("RTOS ASSERT", "STACK OVERFLOW", "MALLOC FAILED", "HardFault")

KEY_NAMES = {
    "PWR": 1, "RUN": 2, "UP": 3, "DOWN": 4, "MODE": 5,
    "AUTO": 6, "RIGHT": 7, "OK": 8, "LEFT": 9,
}
KEY_CODES = {code: name for name, code in KEY_NAMES.items()}
VERBS = {"tap", "click", "press", "release", "hold", "chord", "wait",
         "status", "raw"}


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
    ports.sort(key=lambda p: int(re.sub(r"\D", "", p) or 0))
    return ports


class Console:
    def __init__(self, port, baud=115200, verbose=False):
        self.ser = serial.Serial(port, baud, timeout=0.05)
        self.verbose = verbose
        self.buf = bytearray()
        self.ser.reset_input_buffer()

    def close(self):
        self.ser.close()

    def _read_until(self, pattern, timeout):
        """Read until `pattern` matches the buffer; return (text, matched)."""
        if isinstance(pattern, bytes):
            pattern = re.compile(re.escape(pattern))
        deadline = time.time() + timeout
        while True:
            match = pattern.search(self.buf)
            if match:
                text = bytes(self.buf[:match.end()])
                del self.buf[:match.end()]
                return text, True
            if time.time() >= deadline:
                text = bytes(self.buf)
                self.buf.clear()
                return text, False
            try:
                chunk = self.ser.read(256)
            except serial.SerialException:
                text = bytes(self.buf)
                self.buf.clear()
                return text, False
            if chunk:
                self.buf.extend(chunk)
            else:
                time.sleep(0.005)

    def drain(self, quiet=0.05):
        """Discard already-printed output (key events, test progress).

        Every injected edge is also printed as `KEY ... down/up` followed by a
        prompt.  Those lines belong to the previous action, but they look like
        a command response, so clear them before the next request.  Wait for a
        short quiet period instead of relying on a single read, because CDC
        output arrives in bursts.
        """
        self.buf.clear()
        deadline = time.time() + quiet
        while time.time() < deadline:
            try:
                chunk = self.ser.read(256)
            except serial.SerialException:
                return
            if chunk:
                deadline = time.time() + quiet
            else:
                time.sleep(0.005)

    def cmd(self, line, timeout=10.0, expect=None, attempts=3):
        """Send one console line and return (output, matched).

        `matched` means the expected response was seen, not just that a prompt
        arrived: key events queued by a previous injection also end in a
        prompt and would otherwise look like the answer to this command.
        """
        text = ""
        found = False
        for _ in range(max(1, attempts)):
            self.drain()
            self.ser.write(line.encode() + b"\r")
            deadline = time.time() + timeout
            while True:
                remaining = deadline - time.time()
                if remaining <= 0:
                    break
                out, prompt = self._read_until(PROMPT, remaining)
                text += out.decode(errors="replace")
                if expect is None:
                    found = prompt
                    break
                if re.search(expect, text):
                    found = True
                    break
            if found:
                break
        if self.verbose:
            print(f"----- {line}\n{text}", end="" if text.endswith("\n") else "\n")
        return text, found

    def sync(self, timeout=5.0):
        """Drain the boot banner and prove the console answers a command."""
        self._read_until(PROMPT, 0.5)
        text, matched = self.cmd("help", timeout=timeout, expect=r"commands:",
                                 attempts=2)
        return text, matched


def open_console(port, baud, timeout, verbose=False):
    """Open an explicit port or scan for the CDC device until `timeout`."""
    deadline = time.time() + timeout
    while True:
        ports = [port] if port != "auto" else find_ports()
        for candidate in ports:
            try:
                con = Console(candidate, baud, verbose=verbose)
            except serial.SerialException:
                continue
            text, ok = con.sync()
            if ok:
                faults = [f for f in FAULTS if f in text]
                if faults:
                    con.close()
                    sys.exit("firmware fault before first command: %s"
                             % ", ".join(faults))
                if "key press" not in text and "key chord" not in text:
                    con.close()
                    sys.exit("firmware has no `key` command; build and flash "
                             "the current image first")
                return con, candidate
            con.close()
        if time.time() >= deadline:
            where = "a DSO-510 CDC port" if port == "auto" else port
            sys.exit("timed out waiting for the console on %s" % where)
        time.sleep(0.3)


def canonical_key(token):
    name = token.strip().upper()
    if name in KEY_NAMES:
        return name
    if name.isdigit():
        code = int(name)
        if code in KEY_CODES:
            return KEY_CODES[code]
    raise ValueError("unknown key %r (use a name or 2..9)" % token)


def check_key(token):
    name = canonical_key(token)
    if name == "PWR":
        raise ValueError("PWR is EXINT2 and cannot be injected; press the button")
    return name


def run_action(con, action, args, held):
    parts = shlex.split(action)
    if not parts:
        return
    verb = parts[0].lower()

    if verb in ("tap", "click"):
        if len(parts) < 2:
            raise ValueError("%s needs at least one key" % verb)
        for token in parts[1:]:
            name = check_key(token)
            text, ok = con.cmd("key tap %s" % name, expect=r"key:",
                               attempts=1)
            if not ok or "injected tap" not in text:
                sys.exit("tap %s: no answer from the console" % name)
            print("tap %s" % name)
        return

    if verb == "press":
        if len(parts) != 2:
            raise ValueError("press takes exactly one key")
        name = check_key(parts[1])
        text, ok = con.cmd("key press %s" % name, expect=r"key:", attempts=1)
        if not ok or "injected press" not in text:
            sys.exit("press %s: no answer from the console" % name)
        held.add(name)
        print("press %s" % name)
        return

    if verb == "release":
        if len(parts) != 2:
            raise ValueError("release takes exactly one key")
        name = check_key(parts[1])
        text, ok = con.cmd("key release %s" % name, expect=r"key:",
                           attempts=1)
        if not ok or "injected release" not in text:
            sys.exit("release %s: %s" % (name, clean_output(text).strip()))
        held.discard(name)
        print("release %s" % name)
        return

    if verb == "hold":
        if len(parts) != 3:
            raise ValueError("hold takes KEY SECONDS")
        name = check_key(parts[1])
        seconds = float(parts[2])
        if seconds < 0:
            raise ValueError("hold SECONDS must be >= 0")
        text, ok = con.cmd("key press %s" % name, expect=r"key:", attempts=1)
        if not ok or "injected press" not in text:
            sys.exit("hold %s: press was not acknowledged" % name)
        held.add(name)
        time.sleep(seconds)
        # A hold that starts a test blocks the console past the press, so the
        # release may take a while to be acknowledged.
        text, ok = con.cmd("key release %s" % name, expect=r"key:",
                           timeout=max(args.timeout, seconds + 5.0),
                           attempts=1)
        if ok and "injected release" in text:
            held.discard(name)
        print("hold %s %.3fs" % (name, seconds))
        if not ok:
            print("warning: release %s was not acknowledged (console busy?)"
                  % name, file=sys.stderr)
        if seconds >= 3.0:
            print("warning: a %.1fs hold is a long press; on the status page "
                  "it powers the device off" % seconds, file=sys.stderr)
        return

    if verb == "chord":
        if len(parts) > 2:
            raise ValueError("chord takes at most SECONDS")
        seconds = float(parts[1]) if len(parts) == 2 else 0.06
        text, ok = con.cmd("key chord", expect=r"key:", attempts=1)
        if not ok or "injected chord" not in text:
            sys.exit("chord: not acknowledged")
        held.update(("MODE", "OK"))
        time.sleep(seconds)
        for name in ("MODE", "OK"):
            text, ok = con.cmd("key release %s" % name, expect=r"key:",
                               attempts=1)
            if not ok or "injected release" not in text:
                sys.exit("chord: release %s was not acknowledged" % name)
            held.discard(name)
        print("chord MODE+OK %.3fs" % seconds)
        return

    if verb == "wait":
        if len(parts) != 2:
            raise ValueError("wait takes SECONDS")
        seconds = float(parts[1])
        time.sleep(max(0.0, seconds))
        print("wait %.3fs" % seconds)
        return

    if verb == "status":
        text, ok = con.cmd("key", expect=r"key state:", attempts=2)
        if not ok:
            sys.exit("status: no answer from the console")
        print("status:")
        print(clean_output(text))
        return

    if verb == "raw":
        line = action.split(maxsplit=1)
        if len(line) != 2 or not line[1].strip():
            raise ValueError("raw needs a console command")
        text, ok = con.cmd(line[1].strip(), timeout=args.timeout)
        print(clean_output(text))
        if not ok:
            print("warning: raw command timed out", file=sys.stderr)
        return

    raise ValueError("unknown action %r (tap/press/release/hold/chord/wait/"
                     "status/raw)" % parts[0])


def clean_output(text):
    """Drop CRs and the console prompts from a captured response."""
    text = text.replace("\r", "").replace("\n> ", "\n")
    if text.startswith("> "):
        text = text[2:]
    return text.strip()


def group_actions(tokens):
    """Turn ['tap', 'OK', 'hold', 'RUN', '2.2'] into two whole actions.

    This lets the positional form work both quoted ("tap OK") and unquoted
    (tap OK), without requiring every key name to be a separate argument.
    """
    actions = []
    for token in tokens:
        token = token.strip()
        if not token:
            continue
        verb = token.split(maxsplit=1)[0].lower()
        if verb in VERBS or not actions:
            actions.append(token)
        else:
            actions[-1] += " " + token
    return actions


def read_script(path):
    if path == "-":
        lines = sys.stdin.readlines()
        label = "<stdin>"
    else:
        with open(path) as fh:
            lines = fh.readlines()
        label = path
    actions = []
    for number, line in enumerate(lines, 1):
        line = line.split("#", 1)[0].strip()
        if not line:
            continue
        try:
            shlex.split(line)
        except ValueError as exc:
            sys.exit("%s:%d: %s" % (label, number, exc))
        actions.append(line)
    return actions


def main():
    ap = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("actions", nargs="*", metavar="ACTION",
                    help="quoted action, e.g. 'tap OK' or 'hold RUN 2.2'")
    ap.add_argument("--port", default="auto",
                    help="serial port, or 'auto' to scan for 2e3c:5740")
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--file", metavar="FILE",
                    help="read actions from FILE ('-' for stdin)")
    ap.add_argument("--repeat", type=int, default=1,
                    help="run the whole action list N times (default 1)")
    ap.add_argument("--keep-down", action="store_true",
                    help="leave keys pressed by `press` down when the tool "
                         "exits (default: release them)")
    ap.add_argument("--gap", type=float, default=0.0,
                    help="seconds between repetitions (default 0)")
    ap.add_argument("--connect-timeout", type=float, default=10.0,
                    help="seconds to wait for the console (default 10)")
    ap.add_argument("--timeout", type=float, default=10.0,
                    help="seconds to wait for one command (default 10)")
    ap.add_argument("--verbose", action="store_true")
    args = ap.parse_args()

    actions = group_actions(args.actions)
    if args.file:
        actions.extend(read_script(args.file))
    if not actions:
        ap.error("no actions (give one or more ACTIONs or --file FILE)")

    # Validate keys/verbs before touching the device, so a typo does not leave
    # a key pressed or a half-run sequence.
    for action in actions:
        parts = shlex.split(action)
        if not parts:
            sys.exit("empty action")
        verb = parts[0].lower()
        if verb in ("tap", "click"):
            if len(parts) < 2:
                sys.exit("%s: expected at least one KEY" % verb)
            for token in parts[1:]:
                check_key(token)
        elif verb in ("press", "release"):
            if len(parts) != 2:
                sys.exit("%s: expected KEY" % verb)
            check_key(parts[1])
        elif verb == "hold":
            if len(parts) != 3:
                sys.exit("hold: expected KEY SECONDS")
            check_key(parts[1])
            float(parts[2])
        elif verb == "chord":
            if len(parts) > 2:
                sys.exit("chord: expected [SECONDS]")
            if len(parts) == 2:
                float(parts[1])
        elif verb == "wait":
            if len(parts) != 2:
                sys.exit("wait: expected SECONDS")
            float(parts[1])
        elif verb not in ("status", "raw"):
            sys.exit("unknown action %r" % parts[0])
        elif verb == "raw" and len(parts) < 2:
            sys.exit("raw: expected a console command")

    con, port = open_console(args.port, args.baud, args.connect_timeout,
                             args.verbose)
    print("console %s" % port)
    held = set()
    try:
        for run in range(max(1, args.repeat)):
            if run:
                time.sleep(max(0.0, args.gap))
            for action in actions:
                run_action(con, action, args, held)
    except ValueError as exc:
        sys.exit(str(exc))
    except KeyboardInterrupt:
        print("\ninterrupted; releasing keys pressed by this run",
              file=sys.stderr)
        return 130
    finally:
        if not args.keep_down:
            for name in sorted(held):
                try:
                    text, ok = con.cmd("key release %s" % name,
                                       expect=r"key:", attempts=1)
                    if ok and "injected release" in text:
                        print("release %s (cleanup)" % name)
                except Exception:
                    pass
        con.close()


if __name__ == "__main__":
    try:
        main()
    except ValueError as exc:
        sys.exit(str(exc))
