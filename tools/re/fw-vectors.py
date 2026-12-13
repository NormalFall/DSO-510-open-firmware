#!/usr/bin/env python3
"""Print DSO-510 vector-table facts using the correct image base (0x08007000)."""

import hashlib
import os
import struct
import sys

DEFAULT_FW = "firmware/stock/APP_DSO-510_V2.0.5_250114.bin"
DEFAULT_BASE = 0x08007000

EXCEPTIONS = [
    "SP", "Reset", "NMI", "HardFault", "MemManage", "BusFault", "UsageFault",
    "rsv", "rsv", "rsv", "rsv", "SVCall", "DebugMon", "rsv", "PendSV", "SysTick",
]

# AT32F403A IRQ names (from vendor/at32f403a/at32f403a_407.h).
# Gaps are reserved on this part.
IRQ_NAMES = [
    "WWDT", "PVM", "TAMPER", "RTC", "FLASH", "CRM",
    "EXINT0", "EXINT1", "EXINT2", "EXINT3", "EXINT4",
    "DMA1_Channel1", "DMA1_Channel2", "DMA1_Channel3", "DMA1_Channel4",
    "DMA1_Channel5", "DMA1_Channel6", "DMA1_Channel7",
    "ADC1_2", "USBFS_H_CAN1_TX", "USBFS_L_CAN1_RX0", "CAN1_RX1", "CAN1_SE",
    "EXINT9_5", "TMR1_BRK_TMR9", "TMR1_OVF_TMR10", "TMR1_TRG_HALL_TMR11",
    "TMR1_CH", "TMR2_GLOBAL", "TMR3_GLOBAL", "TMR4_GLOBAL",
    "I2C1_EVT", "I2C1_ERR", "I2C2_EVT", "I2C2_ERR", "SPI1", "SPI2_I2S2EXT",
    "USART1", "USART2", "USART3", "EXINT15_10", "RTCAlarm", "USBFSWakeUp",
    "TMR8_BRK_TMR12", "TMR8_OVF_TMR13", "TMR8_TRG_HALL_TMR14", "TMR8_CH",
    "ADC3", "XMC", "SDIO1", "TMR5_GLOBAL", "SPI3_I2S3EXT", "UART4", "UART5",
    "TMR6_GLOBAL", "TMR7_GLOBAL", "DMA2_Channel1", "DMA2_Channel2",
    "DMA2_Channel3", "DMA2_Channel4_5", "SDIO2", "I2C3_EVT", "I2C3_ERR", "SPI4",
    "reserved64", "reserved65", "reserved66", "reserved67",
    "CAN2_TX", "CAN2_RX0", "CAN2_RX1", "CAN2_SE", "ACC",
    "USBFS_MAPH", "USBFS_MAPL", "DMA2_Channel6_7", "USART6", "UART7", "UART8",
    "reserved79", "reserved80",
]


def main() -> int:
    fw = sys.argv[1] if len(sys.argv) > 1 else os.environ.get("FW", DEFAULT_FW)
    base = int(os.environ.get("FW_LOAD_ADDR", hex(DEFAULT_BASE)), 0)
    data = open(fw, "rb").read()

    print(f"file      : {fw}")
    print(f"size      : {len(data):#x} ({len(data)} bytes)")
    print(f"sha256    : {hashlib.sha256(data).hexdigest()}")
    print(f"md5       : {hashlib.md5(data).hexdigest()}")
    print(f"image base: {base:#010x}")
    print()

    print("System exception vectors")
    print(f"{'idx':>3}  {'name':<14} {'vector':>10}  {'file offset':>11}")
    for i, name in enumerate(EXCEPTIONS):
        vec = struct.unpack_from("<I", data, i * 4)[0]
        off = "-" if i == 0 else f"{vec - base:#x}" if base <= vec < base + len(data) else "?"
        print(f"{i:3}  {name:<14} {vec:#010x}  {off:>11}")

    # The app uses 97 entries (0x184 bytes): 16 system + 81 IRQs.
    n_irq = (0x184 // 4) - 16
    default = None
    irq = []
    for i in range(n_irq):
        vec = struct.unpack_from("<I", data, 0x40 + i * 4)[0]
        irq.append(vec)

    counts = {}
    for vec in irq:
        counts[vec] = counts.get(vec, 0) + 1
    if counts:
        default = max(counts, key=counts.get)

    print()
    print(f"IRQs: {n_irq} entries; default handler {default:#010x} used by {counts.get(default, 0)} IRQs")
    print()
    print("Non-default IRQ handlers")
    print(f"{'IRQ':>3}  {'name':<22} {'vector':>10}  {'file offset':>11}")
    for i, vec in enumerate(irq):
        if vec and vec != default:
            off = vec - base if base <= vec < base + len(data) else None
            name = IRQ_NAMES[i] if i < len(IRQ_NAMES) else "?"
            print(f"{i:3}  {name:<22} {vec:#010x}  {off:#x}" if off is not None else
                  f"{i:3}  {name:<22} {vec:#010x}  ?")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
