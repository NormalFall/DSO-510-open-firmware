#!/usr/bin/env python3
"""Save the DSO-510 framebuffer as a PNG through the USB CDC console.

The firmware `shot` command prints a one-line header, then 320*240 raw
little-endian RGB565 pixels over USB CDC, then a trailer.  The payload is not
mirrored to USART1 (that would take 13 s at 115200), so only the USB port can
be used.

Usage:
    python3 tools/screenshot.py --port /dev/ttyACM0 [-o shot.png]

Requires pyserial (in Nix: nix shell nixpkgs#python3Packages.pyserial).
"""

import argparse
import re
import struct
import sys
import time
import zlib

try:
    import serial
except ImportError:  # pragma: no cover - host convenience script
    sys.exit("pyserial is required: nix shell nixpkgs#python3Packages.pyserial")


HEADER_RE = re.compile(rb"shot: framebuffer (\d+)x(\d+) rgb565le (\d+) bytes")
# The prompt is "\r\n> "; a bare "> " also occurs in the banner ("-> PLL")
# and in help ("test key <n>  inject ...").
PROMPT_RE = re.compile(rb"(?:\r\n|\A)> ")


def read_until(port, pattern, timeout):
    """Read until `pattern` matches the accumulated buffer; return (match, rest)."""
    if isinstance(pattern, bytes):
        pattern = re.compile(re.escape(pattern))
    buf = b""
    deadline = time.time() + timeout
    while time.time() < deadline:
        chunk = port.read(256)
        if chunk:
            buf += chunk
            match = pattern.search(buf)
            if match:
                return match, buf[match.end():]
    raise TimeoutError("timed out waiting for %r" % pattern.pattern)


def read_exact(port, count, timeout=30.0):
    buf = bytearray()
    deadline = time.time() + timeout
    while len(buf) < count and time.time() < deadline:
        chunk = port.read(count - len(buf))
        if chunk:
            buf += chunk
    if len(buf) != count:
        raise TimeoutError("got %d of %d bytes" % (len(buf), count))
    return bytes(buf)


def rgb565_to_rgb888(data):
    out = bytearray(len(data) // 2 * 3)
    o = 0
    for i in range(0, len(data), 2):
        px = data[i] | (data[i + 1] << 8)
        r = (px >> 11) & 0x1F
        g = (px >> 5) & 0x3F
        b = px & 0x1F
        out[o + 0] = (r << 3) | (r >> 2)
        out[o + 1] = (g << 2) | (g >> 4)
        out[o + 2] = (b << 3) | (b >> 2)
        o += 3
    return bytes(out)


def write_png(path, width, height, rgb):
    stride = width * 3
    raw = bytearray()
    for row in range(height):
        raw.append(0)  # filter: none
        raw += rgb[row * stride:(row + 1) * stride]

    def chunk(tag, payload):
        body = tag + payload
        return (struct.pack(">I", len(payload)) + body +
                struct.pack(">I", zlib.crc32(body) & 0xFFFFFFFF))

    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(bytes(raw), 6))
    png += chunk(b"IEND", b"")
    with open(path, "wb") as fh:
        fh.write(png)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--port", default="/dev/ttyACM0")
    ap.add_argument("-o", "--out", default="screenshot.png")
    ap.add_argument("--timeout", type=float, default=20.0,
                    help="seconds to wait for each step")
    args = ap.parse_args()

    with serial.Serial(args.port, 115200, timeout=0.2) as port:
        # Drain the boot banner / phantom bytes, then wait for the prompt.
        # The firmware only prints "> " after a command, so poke it once.
        port.reset_input_buffer()
        time.sleep(1.0)
        port.reset_input_buffer()
        port.write(b"info\r")
        read_until(port, PROMPT_RE, args.timeout)
        port.reset_input_buffer()

        port.write(b"shot\r")
        match, rest = read_until(port, HEADER_RE, args.timeout)
        width, height, size = (int(match.group(1)), int(match.group(2)),
                               int(match.group(3)))
        if size != width * height * 2:
            sys.exit("unexpected payload size %d for %dx%d" % (size, width,
                                                               height))

        payload = rest[:size]
        if len(payload) < size:
            payload += read_exact(port, size - len(payload), args.timeout)
        read_until(port, rb"shot: end", args.timeout)
        port.reset_input_buffer()

    write_png(args.out, width, height, rgb565_to_rgb888(payload))
    print("saved %s (%dx%d)" % (args.out, width, height))


if __name__ == "__main__":
    main()
