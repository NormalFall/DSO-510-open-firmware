#!/usr/bin/env python3
"""Render the GUI library sample screen on the host and save it as a PNG.

Builds `tools/gui_preview.c` together with the real `src/dso510/gui.c` and
`src/dso510/font_spleen.c` using the host C compiler, runs it, and converts
the 320x240 RGB565 framebuffer to PNG.  No pyserial, no scope.

Usage:
    python3 tools/gui_preview.py [-o gui-preview.png] [--scale 2] [--cc cc]

Needs a host compiler (in Nix: `nix shell nixpkgs#gcc`) and nothing else; the
PNG writer is plain zlib.
"""

import argparse
import os
import struct
import subprocess
import sys
import tempfile
import zlib

WIDTH, HEIGHT = 320, 240
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)


def rgb565_to_rgb888(v):
    r = (v >> 11) & 0x1F
    g = (v >> 5) & 0x3F
    b = v & 0x1F
    return (r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2)


def chunk(tag, data):
    return (struct.pack(">I", len(data)) + tag + data +
            struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF))


def write_png(path, framebuffer, scale):
    rows = []
    for y in range(HEIGHT):
        px = []
        for x in range(WIDTH):
            i = (y * WIDTH + x) * 2
            rgb = bytes(rgb565_to_rgb888(framebuffer[i] | (framebuffer[i + 1] << 8)))
            px.append(rgb * scale)
        line = b"\x00" + b"".join(px)
        rows.extend([line] * scale)

    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", WIDTH * scale, HEIGHT * scale,
                                      8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(b"".join(rows), 9))
    png += chunk(b"IEND", b"")
    with open(path, "wb") as f:
        f.write(png)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("-o", "--out", default="gui-preview.png")
    ap.add_argument("--scale", type=int, default=2,
                    help="integer upscale of the PNG (default 2)")
    # Not $CC: the dev shell points that at arm-none-eabi-gcc.
    ap.add_argument("--cc", default="cc",
                    help="host C compiler (default: cc)")
    args = ap.parse_args()

    with tempfile.TemporaryDirectory() as tmp:
        exe = os.path.join(tmp, "gui_preview")
        raw = os.path.join(tmp, "gui_preview.raw")
        cmd = [
            args.cc, "-O1", "-std=gnu11", "-Wall", "-Wextra",
            "-I", os.path.join(ROOT, "src"),
            "-I", os.path.join(ROOT, "src", "dso510"),
            os.path.join(HERE, "gui_preview.c"),
            os.path.join(ROOT, "src", "dso510", "gui.c"),
            os.path.join(ROOT, "src", "dso510", "font_spleen.c"),
            "-o", exe,
        ]
        try:
            subprocess.run(cmd, check=True)
        except FileNotFoundError:
            sys.exit(f"host compiler '{args.cc}' not found "
                     "(in Nix: nix shell nixpkgs#gcc)")
        subprocess.run([exe, raw], check=True)

        with open(raw, "rb") as f:
            framebuffer = f.read()
        if len(framebuffer) != WIDTH * HEIGHT * 2:
            sys.exit(f"{raw}: {len(framebuffer)} bytes, "
                     f"expected {WIDTH * HEIGHT * 2}")

        write_png(args.out, framebuffer, args.scale)
    print(f"wrote {args.out}")


if __name__ == "__main__":
    main()
