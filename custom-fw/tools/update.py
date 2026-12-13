#!/usr/bin/env python3
"""Upload a firmware image to the DSO-510 over its USB CDC console.

The app stages the image in the W25Q64 at 0x400000, verifies CRC32, then a
RAM-resident routine programs the internal application region and jumps to
the new app.  The vendor bootloader is not touched.

The image is sent exactly as built: no padding to the stock app size is
applied, because neither the bootloader nor the app updater looks at the
image length beyond the 4K..0x45480 sanity range.

Usage:
  python3 tools/update.py --port /dev/ttyACM0 build/dso510-custom.bin
"""

import argparse
import binascii
import re
import sys
import time

import serial

MAX_LEN = 0x45480
MIN_LEN = 0x1000
CHUNK = 128

# The console prompt is "\r\n> ".  A bare ">" also matches the banner's
# "-> PLL 240 MHz" and the help text's "update <len> <crc32>", which would
# return before the real prompt and leave output queued.
PROMPT = re.compile(rb"(?:\r\n|\A)> ")


def read_until(ser, needle, timeout):
    """Read until `needle` (bytes or compiled pattern) matches; (buf, found)."""
    pat = (needle if hasattr(needle, "search")
           else re.compile(re.escape(needle)))
    deadline = time.time() + timeout
    buf = bytearray()
    while time.time() < deadline:
        try:
            data = ser.read(256)
        except serial.SerialException:
            return bytes(buf), False
        if data:
            buf.extend(data)
            if pat.search(buf):
                return bytes(buf), True
        else:
            time.sleep(0.02)
    return bytes(buf), False


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", required=True)
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--timeout", type=float, default=90.0)
    ap.add_argument("firmware")
    args = ap.parse_args()

    with open(args.firmware, "rb") as f:
        image = bytearray(f.read())

    if len(image) > MAX_LEN:
        print(f"image too large: {len(image)} > {MAX_LEN}", file=sys.stderr)
        return 1

    if len(image) < MIN_LEN:
        print(f"image too small: {len(image)} < {MIN_LEN}", file=sys.stderr)
        return 1

    crc = binascii.crc32(image) & 0xFFFFFFFF
    length = len(image)

    print(f"port : {args.port}")
    print(f"image: {length} bytes, crc32 0x{crc:08X}")

    ser = serial.Serial(args.port, args.baud, timeout=0.2)
    try:
        # Drain the banner/prompt.
        ser.reset_input_buffer()
        time.sleep(0.3)
        ser.write(b"\r")
        read_until(ser, PROMPT, 1.0)

        cmd = f"update {length} 0x{crc:08X}\r".encode()
        ser.write(cmd)
        print("waiting for staging erase / READY...")
        out, ok = read_until(ser, b"READY", args.timeout)
        if not ok:
            sys.stdout.buffer.write(out)
            print("\nno READY from device", file=sys.stderr)
            return 1

        print("sending image...")
        sent = 0
        for off in range(0, length, CHUNK):
            chunk = image[off:off + CHUNK]
            ser.write(chunk)
            sent += len(chunk)
            if (sent // CHUNK) % 32 == 0:
                print(f"  {sent}/{length}", end="\r", flush=True)
            time.sleep(0.002)
        print(f"  {length}/{length}")

        print("waiting for CRC/programming result...")
        out, ok = read_until(ser, b"OK", args.timeout)
        sys.stdout.buffer.write(out)
        sys.stdout.flush()
        if not ok:
            print("\nno OK from device", file=sys.stderr)
            return 1

        # The app disconnects USB and jumps to the new firmware.
        print("\nupdate accepted; device should reboot into the new app")
        return 0
    finally:
        ser.close()


if __name__ == "__main__":
    sys.exit(main())
