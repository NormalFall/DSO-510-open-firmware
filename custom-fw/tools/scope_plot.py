#!/usr/bin/env python3
"""Read a DSO-510 scope CSV capture from USART1 and plot it."""

import argparse
import sys

import serial
import matplotlib.pyplot as plt


def read_capture(port, baud, samples, rate, timeout=5.0):
    ser = serial.Serial(port, baud, timeout=timeout)
    try:
        ser.reset_input_buffer()
        ser.write(f"scope {samples} {rate}\r".encode())
        ser.flush()

        values = []
        in_csv = False
        while len(values) < samples:
            line = ser.readline().decode("ascii", "replace").strip()
            if not line:
                continue
            if line.startswith("# capture"):
                print(line)
            elif line.startswith("# scope"):
                print(line)
            elif line == "index,value":
                in_csv = True
            elif in_csv:
                try:
                    idx, val = line.split(",", 1)
                    values.append(int(val))
                except ValueError:
                    continue
        return values
    finally:
        ser.close()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("port", help="serial port, e.g. /dev/ttyUSB0")
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--samples", type=int, default=512)
    ap.add_argument("--rate", type=int, default=100000)
    ap.add_argument("--save", help="write the samples as CSV")
    ap.add_argument("--no-plot", action="store_true")
    args = ap.parse_args()

    values = read_capture(args.port, args.baud, args.samples, args.rate)
    if not values:
        print("no samples received", file=sys.stderr)
        return 1

    if args.save:
        with open(args.save, "w") as f:
            f.write("index,value\n")
            for i, v in enumerate(values):
                f.write(f"{i},{v}\n")
        print(f"wrote {args.save}")

    if not args.no_plot:
        t = [i / args.rate for i in range(len(values))]
        plt.plot(t, values)
        plt.xlabel("time (s)")
        plt.ylabel("ADC (8-bit)")
        plt.title(f"DSO-510 custom firmware - {len(values)} samples @ {args.rate} Hz")
        plt.grid(True)
        plt.show()

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
