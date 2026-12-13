#!/usr/bin/env python3
"""Dump the recovered DSO-510 dispatch tables at the correct image base."""

import os
import struct
import sys

DEFAULT_FW = "firmware/stock/APP_DSO-510_V2.0.5_250114.bin"
DEFAULT_BASE = 0x08007000

# (RAM address, description) for the objects created in main.
OBJECTS = [
    (0x20001ECC, "queue_display_events (len 30, item 0)"),
    (0x20001ED0, "queue_key_events (len 15, item 1)"),
    (0x20001ED4, "sem_display (len 1, item 0)"),
    (0x20001ED8, "sem_aux (len 1, item 0)"),
    (0x20001EDC, "Timer1 handle (10 ms)"),
    (0x20001EE0, "Timer2 handle (1000 ms)"),
    (0x20001EE4, "task_display handle"),
    (0x20001EE8, "task_key handle"),
    (0x20001EEC, "task_osc handle"),
]


def main() -> int:
    fw = sys.argv[1] if len(sys.argv) > 1 else os.environ.get("FW", DEFAULT_FW)
    base = int(os.environ.get("FW_LOAD_ADDR", hex(DEFAULT_BASE)), 0)
    data = open(fw, "rb").read()

    def word(addr: int) -> int:
        return struct.unpack_from("<I", data, addr - base)[0]

    print(f"image base: {base:#010x}")
    print()
    print("FreeRTOS objects created by main (RAM):")
    for addr, desc in OBJECTS:
        print(f"  {addr:#010x}  {desc}")
    print()

    print("display_handler_table @ 0x08034bd0 (30 entries, message ID -> handler)")
    for i in range(30):
        handler = word(0x08034BD0 + 4 * i) & ~1
        tag = "display_noop" if handler == 0x0800DA90 else f"display_handler_{i:02d}"
        print(f"  {i:2}  {handler:#010x}  {tag}")
    print()

    print("key_handler_table @ 0x0802dca8 (14 entries, key code -> handler)")
    for key in range(1, 15):
        handler = word(0x0802DCA8 + 4 * (key - 1)) & ~1
        print(f"  key {key:2}  {handler:#010x}  key_handler_{key:02d}")
    print()

    print("key scan tables used by timer1_cb_10ms:")
    print("  key_scan_codes @ 0x080349e4 (17 bytes, 0x00 = placeholder):")
    codes = data[0x080349E4 - base:0x080349E4 - base + 17]
    print("    " + " ".join(f"{b:02x}" for b in codes))
    print("  key_scan_ports @ 0x080349f8:")
    for i in range(9):
        print(f"    [{i}] {word(0x080349F8 + 4 * i):#010x}")
    print("  key_scan_masks @ 0x08034a1c (9 x 16-bit):")
    masks = struct.unpack_from("<9H", data, 0x08034A1C - base)
    print("    " + " ".join(f"{m:#06x}" for m in masks))
    print("  adjacent table @ 0x08034a2e (timebase/voltage values, not key masks):")
    tbl = struct.unpack_from("<9H", data, 0x08034A2E - base)
    print("    " + " ".join(f"{v}" for v in tbl))

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
