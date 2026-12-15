# DSO-510 firmware reverse-engineering notes

> **Safety:** the vendor bootloader (`0x08000000..0x08006FFF`) and settings page
> (`0x08006000..0x080067FF`) are read-only.  Application updates are limited to
> `0x08007000..0x0804C480`.  See `README.md` for the project safety policy and
> recovery instructions.

## Firmware

| Item | Value |
| --- | --- |
| File | `firmware/stock/APP_DSO-510_V2.0.5_250114.bin` |
| Size | `0x45480` (283,776 bytes) |
| SHA-256 | `0afd2b1153f66920edfe763f714e3455751ee4d326d6dc852082a8e5c9394d28` |
| MD5 | `06ef5872d30f9a73d96fa6c8fe7defac` |
| Version | `2.0.5` |
| Architecture | ARM Cortex-M, Thumb-2, little-endian |
| Image load address | **`0x08007000`** (not `0x08000000`) |
| Vector table | file offset `0x00000`, `0x184` bytes, 97 entries |
| Runtime vector table | **`0x08007000`** after `main` sets `SCB->VTOR = 0x08007000`; `SystemInit` briefly sets `0x08000000` |
| Initial SP | `0x200375d0` (suggests roughly 224 KiB of SRAM; stack top just below `0x20038000`) |

The file is a raw application image, not a full-flash dump. The bootloader that lives at
`0x08000000..0x08006fff` is **not** included.

## Why the base address matters

The first word of the image is `0x200375d0` (initial SP) and the second is `0x080072f1`
(reset vector). If you load the file at `0x08000000`, the reset vector lands at file offset
`0x72f0`, which is in the middle of a function. If you load it at **`0x08007000`**, every
vector maps to a sensible function start:

```
reset vector 0x080072f1 -> file offset 0x002f0  (startup / Reset_Handler)
hardfault    0x0800b6d9 -> file offset 0x046d8  (infinite loop)
systick      0x0801c671 -> file offset 0x15670  (push {r7,lr}; msr BASEPRI,...)
IRQ6         0x08009361 -> file offset 0x02360  (EXINT0 handler, reads 0x40010414)
IRQ12        0x08008f71 -> file offset 0x01f70  (DMA1_Channel2 handler)
default IRQ  0x08007325 -> file offset 0x00324  (b .)
```

There are two VTOR writes:

- `SystemInit` at `0x0801c6a0` briefly sets `SCB->VTOR = 0x08000000`.
- `main` at `0x080290f8` then sets `SCB->VTOR = 0x08007000`, which is the final runtime
  vector table.

The reset handler also does `ldr.w sp, [0x08000000]`, i.e. it reads the initial SP from the
bootloader's vector table at `0x08000000` (the bootloader is not part of this image). The
**code and final vector table** are both at `0x08007000`.

## Startup chain

With the image loaded at `0x08007000`:

```
0x080072f0  Reset_Handler
  mov sp, #0x20001000              ; temporary stack
  blx 0x08022c64                   ; low-level init / RCC-ish setup
  movw r0,#0x0000
  movt r0,#0x0800
  ldr.w sp,[r0]                    ; SP = *(0x08000000) = 0x200375d0
  blx 0x0801c6a0                   ; SystemInit: CPACR, RCC, VTOR=0x08000000 (temporary)
  bx  0x08007184                   ; __main / C runtime -> main (0x080290f8)
                                     ; main sets VTOR=0x08007000 and creates FreeRTOS objects
```

Useful anchors:

| Symbol (tentative) | Memory | File offset |
| --- | --- | --- |
| `__main` / C runtime | `0x08007184` | `0x00184` |
| `__scatterload` helpers | `0x0800718c` / `0x080072d0` | `0x0018c` / `0x002d0` |
| `Reset_Handler` | `0x080072f0` | `0x002f0` |
| default IRQ handler | `0x08007324` | `0x00324` |
| HardFault handler | `0x0800b6d8` | `0x046d8` |
| SysTick handler | `0x0801c670` | `0x15670` |
| `SystemInit` | `0x0801c6a0` | `0x156a0` |
| low-level init | `0x08022c64` | `0x1bc64` |
| `main` | `0x080290f8` | `0x220f8` |
| `task_display` | `0x0802db54` | `0x26b54` |
| `task_key` | `0x0802dc28` | `0x26c28` |
| `task_osc` | `0x0802dce0` | `0x26ce0` |
| `timer1_cb_10ms` | `0x0802ef00` | `0x27f00` |
| `timer2_cb_1s` | `0x0802f16c` | `0x2816c` |
| EXINT0 (IRQ6) | `0x08009360` | `0x02360` |
| DMA1_Channel2 (IRQ12) | `0x08008f70` | `0x01f70` |
| DMA1_Channel5 (IRQ15) | `0x080091d0` | `0x021d0` |
| DMA1_Channel7 (IRQ17) | `0x08009204` | `0x02204` |
| USBFS_L_CAN1_RX0 (IRQ20) | `0x0801c8b0` | `0x158b0` |
| TMR3_GLOBAL (IRQ29) | `0x0801c728` | `0x15728` |
| TMR8_BRK_TMR12 (IRQ43) | `0x0801c84c` | `0x1584c` |
| TMR8_OVF_TMR13 (IRQ44) | `0x0801c888` | `0x15888` |

The `__main` code at `0x08007184` uses an ARM Compiler-style scatter-load/decompression
table at `0x080071b8`; the compressed data/table lives near the end of the image. This is
normal C-runtime startup, not a second firmware.

## MCU / platform

**Artery AT32F403A** (confirmed). The 97-entry vector table (16 system + 81 IRQ) and IRQ
names match the vendor `AT32F403Axx_v2.svd` / `at32f403a_407.h`.

- `AT32    Disk0           2.00` at file offset `0x18804` — USB Mass Storage INQUIRY
  vendor/product/revision strings.
- `FAT32` at file offset `0x1897c` — FatFs string.
- Peripheral bases confirmed against the vendor header:
  - `0x40010400` — EXINT
  - `0x40010800`/`0x40010C00`/`0x40011000`/`0x40011400` — GPIOA/B/C/D
  - `0x40012400` — ADC1, `0x40012800` — ADC2, `0x40013C00` — ADC3
  - `0x40020000` — DMA1, `0x40020400` — DMA2
  - `0x40021000` — CRM (clock/reset)
  - `0x40005C00` — USBFS
  - `0x40000000` — TMR2, `0x40000400` — TMR3, `0x40001800` — TMR12
  - `0x40013400` — TMR8, `0x40014C00` — TMR9, `0x40015400` — TMR11
  - `0xE000ED88` / `0xE000ED08` — CPACR / VTOR
- Non-default IRQs: EXINT0 (6), DMA1_Channel2 (12), DMA1_Channel5 (15),
  DMA1_Channel7 (17), USBFS_L_CAN1_RX0 (20), TMR3_GLOBAL (29),
  TMR8_BRK_TMR12 (43), TMR8_OVF_TMR13 (44). Everything else uses the default handler
  `0x08007324` (`b .`).
- Vendor SVD/header/license are in `vendor/at32f403a/`.

Hardware confirmed/derived from the image and community teardown:

- **MCU:** AT32F403AVGT7 (Cortex-M4F), 240 MHz clock tree.
- **External ADC:** 3PA1030-class parallel ADC, read through **PB0–PB7**; PB8 is the
  sample clock (`TMR4_CH3`) and PA0 is the trigger input (`EXINT0`).  The stock
  firmware has a full `EXINT0` trigger handler and TMR12 holdoff logic, but never
  enables the line - see [`notes/trigger.md`](notes/trigger.md).
- **SPI flash:** W25Q64 (8 MiB) on **SPI3** (PC10/11/12, CS = PD12). The app implements
  the standard NOR commands (`0x03`, `0x02`, `0x20`, `0x05`, `0x90`).
- **LCD:** 2.8" 320x240, 16 bpp, ST7789-class 8080 bus through **XMC bank1**:
  command `0x6001FFFE`, data `0x60020000`, RS = A17.  XMC timing is `BK1CTRL1=0x5010`,
  `BK1TMG1=0x02020424`, `BK1TMGWR1=0x02020202`.
- **Signal generator:** DAC1 on PA4, triggered by TMR6, fed by DMA2 channel 3 from a
  100-sample wave table.
- **Keys:** 9 keys on PB13/14/15, PC6/7/8/9, PD2/PD13; short codes 1..9 and long codes
  0x0A..0x0E.
- **Clock:** HEXT 8 MHz / 2 × 60 = **240 MHz** SCLK, AHB 240, APB1/APB2 120 MHz.

## Recovered peripheral layout

`docs/notes/peripheral-layout.md` contains the complete recovered map: memory/boot layout,
clock tree, every GPIO pin, key scan table, SPI3/W25Q64 command set, XMC/LCD init
sequence and timings, external ADC/DMA/timer capture path, DAC/TMR6 signal generator,
battery ADC channel, USB/IAP path and the IRQ map.

The machine-readable recovery scripts are:

```sh
python3 tools/re/fw-gpio.py          # GPIO_Init calls -> port/pin/mode/pull/drive
python3 tools/re/fw-peripherals.py --detail docs/notes/peripheral-access.txt
python3 tools/re/fw-vectors.py
```

## Custom firmware

`custom-fw/` is a small, buildable FreeRTOS-based image linked at
`0x08007000` (kernel, tasks and IPC are described in `custom-fw/README.md`).
It has been verified on hardware: cold-boot LCD init works after configuring the
XMC pin mux, K1 powers the unit off through PD3, and the in-app updater
programs the application region and reboots into the new image.  The firmware
exposes a USB CDC-ACM console (`/dev/ttyACM0`, 2e3c:5740) and a USART1 console
on PA9/PA10 at 115200 8N1 (`help`, `info`, `tasks`, `flash`, `keys`, `lcd`,
`sine on|off`, `buzzer off`, `scope`, `selftest`, `dacdbg`, `dacrate`, `off`,
`iap hold`, `iapflag`, `update`, `dump`).  The reusable
API lives in `custom-fw/src/dso510/dso510.h`; the external-ADC oscilloscope capture
is in `custom-fw/src/dso510/scope.c` and streams CSV over the console.  The USB CDC console (`custom-fw/src/usb_serial.c`, using the AT32 USB device stack)
and a small text/UI library (`custom-fw/src/dso510/gui.c`) render a 320x240 status page
with uptime, flash ID, charger, keys, DMA state, scope stats and a waveform
preview; the text uses the BSD-licensed Spleen 5x8 and 8x16 bitmap fonts.  The
custom `update` command stages a new image in the W25Q64 at `0x400000`,
verifies CRC32, and uses a RAM-resident programmer to write only the
application region (`0x08007000` + the image size, rounded up to 2 KiB); the
bootloader and settings page
are untouched.  The host uploader is `custom-fw/tools/update.py` (or
`make update PORT=/dev/ttyACM0`).  `iap hold` remains the physical-key fallback.
The demo reproduces the recovered clock tree, prints over USART1 (PA9), reads the W25Q64 ID over
SPI3, scans the nine keys, drives the ST7789-class LCD through XMC, and outputs a 1 kHz
sine on DAC1/PA4 (TMR6 -> DMA2 C3).  See `custom-fw/README.md` for the
build/flash instructions and for the task layout.

```sh
cd custom-fw && make
make report   # image size, SHA-256, section sizes, .ramfunc range, free RAM
# build/dso510-custom.bin -> raw image, unpadded; copy it to the IAP volume

# or, with Nix:
nix build .#custom-fw
```

## Stock firmware: FreeRTOS architecture

The shipping application is a FreeRTOS application (`IDLE` and `Tmr Svc`
strings are present).
`main` creates three application tasks, two software timers and four queue/semaphore objects:

| Object | Entry / period | Priority / length | Stack / item size | RAM handle |
| --- | --- | --- | --- | --- |
| `display` task | `0x0802db54` | 2 | 512 words (2 KiB) | `0x20001ee4` |
| `key` task | `0x0802dc28` | 4 | 128 words (512 B) | `0x20001ee8` |
| `osc` task | `0x0802dce0` | 1 | 320 words (1.25 KiB) | `0x20001eec` |
| `queue_display_events` | `xQueueCreate(30, 0)` | 30 | 0 | `0x20001ecc` |
| `queue_key_events` | `xQueueCreate(15, 1)` | 15 | 1 byte | `0x20001ed0` |
| `sem_display` | `xQueueCreate(1, 0)` | 1 | 0 | `0x20001ed4` |
| `sem_aux` | `xQueueCreate(1, 0)` | 1 | 0 | `0x20001ed8` |
| `Timer1` | 10 ticks = 10 ms | — | — | `0x20001edc` |
| `Timer2` | 1000 ticks = 1 s | — | — | `0x20001ee0` |

- `task_display` dispatches 30 message IDs through the table at `0x08034bd0`.
- `task_key` dispatches key codes 1..14 through the table at `0x0802dca8`.
- `Timer1` scans GPIOB/C/D for keys, debounces them, and sends key events. It also reads
  `TIM2_CNT` (`0x40000024`) for a frequency counter and maintains 1-second housekeeping.
- `Timer2` handles auto-shutdown/power management and calls the battery monitor at
  `0x08009408` (ADC1 + GPIOA pin 8, sends display message 10).
- `task_osc` is the acquisition/trigger engine.  It reads the external ADC bus on
  GPIOB through DMA1 C3/C5/C7 and DMA2 C1/C2, and uses TMR3/TMR4/TMR5/TMR8 for the
  interleaved sample clocks plus TMR12 for trigger placement.  ADC1 is only the battery
  monitor, not the scope front end.

See `docs/notes/architecture.md` for the full task/queue/timer tables, key/display handler tables,
IRQ map and peripheral map.


## Strings / resources

The application is a handheld oscilloscope with a signal generator and USB mass-storage
sharing. Interesting string clusters:

- UI language table around `0x043700`: `Probe:`, `Mode:`, `Edge:`, `Coupling:`, `Model:`,
  `Version:` with German, Spanish, Portuguese, Korean, Chinese, Russian and Japanese
  translations nearby. The UI is multilingual and UTF-8.
- `2:/LOGO/LOGODSO-510.jpg` at `0x043e70`
- `3:/System file/*.jpg` (many numbered UI images) around `0x043e88..`
- `3:/System file/999.bin` at `0x04410a`
- `2:/Screenshot file/%d.bmp`, `2:/Screenshot simple file/%d.bin`
- Waveform/signal-generator strings: `Sine Wave`, `Square Wave`, `Full Wave`,
  `Reverse Step Wave`, `Sawtooth wave`, `Half-wave`, `Lorentz waves`, `Sink Pulse`,
  `Duty Cycle`, `Amplitude`, `Frequency`, `Signal Generator`, `USB Sharing`,
  `Waiting for automatic amplitude calibration`, `Factory Reset`, `Auto Shutdown`.
- `Version:` at `0x043717`; version constant `2.0.5` at `0x008928`.

The image itself is only ~284 KiB and does not contain a full FAT filesystem; the `/2:` and
`/3:` paths refer to FatFs volumes on external storage (SPI flash and/or SD card). The JPEG
resources are therefore not embedded in this `.bin`.

## Reproducing the analysis

The flake gives you the toolchain; the defaults already point at the correct base:

```sh
nix develop                 # default: static + GUI + hardware tools
nix develop .#minimal       # CLI-only
nix develop .#full          # adds angr / pyghidra / ropper / etc.
```

Disassemble the whole image at the correct base:

```sh
arm-none-eabi-objdump -D -b binary -marm -Mforce-thumb \
  --adjust-vma=0x08007000 "$FW" > build/dso510.disasm
```

Rizin:

```sh
rizin -a arm -b 16 -m 0x08007000 "$FW"
# inside rizin: aaa; afl; s 0x080072f0; pdf
```

Recovered dispatch tables and RTOS objects:

```sh
./tools/re/fw-tables.py
```

GPIO / peripheral layout recovery:

```sh
python3 tools/re/fw-gpio.py
python3 tools/re/fw-peripherals.py --detail docs/notes/peripheral-access.txt
python3 tools/re/fw-vectors.py
```

Vendor SVD/header for the AT32F403A are under `vendor/at32f403a/`
(`AT32F403Axx_v2.svd`, `at32f403a_407.h`, `LICENSE`, from the ArteryTek
`AT32F403A_407_Firmware_Library` at commit `29f8bfd95b190fa38070d2e0fbbb9f3871b0b3f5`).

Ghidra headless import:

```sh
nix run .#ghidra-import -- firmware/stock/APP_DSO-510_V2.0.5_250114.bin dso510
# project is created under ./tools/ghidra/projects
```

Or manually:

```sh
ghidra-analyzeHeadless tools/ghidra/projects dso510 \
  -import "$FW" \
  -processor "ARM:LE:32:Cortex" \
  -loader BinaryLoader \
  -loader-baseAddr 0x08007000
```

Python (capstone/unicorn) quick check:

```python
from capstone import Cs, CS_ARCH_ARM, CS_MODE_THUMB, CS_MODE_LITTLE_ENDIAN
code = open("firmware/stock/APP_DSO-510_V2.0.5_250114.bin", "rb").read()
md = Cs(CS_ARCH_ARM, CS_MODE_THUMB | CS_MODE_LITTLE_ENDIAN)
for insn in md.disasm(code[0x2f0:0x320], 0x080072f0):
    print(f"{insn.address:08x}: {insn.mnemonic:8} {insn.op_str}")
```

## Ghidra project

A pre-analyzed project is already created locally at `tools/ghidra/projects/dso510.gpr` (base
`0x08007000`). Open it with:

```sh
ghidra tools/ghidra/projects/dso510.gpr
```

The vector table and the active handlers have been annotated by
`tools/ghidra/scripts/AnnotateVectors.java` (`vector_Reset`, `handler_HardFault`,
`IRQ06_handler`, `Default_IRQ_Handler`, ...). `tools/ghidra/scripts/NameSymbols.java` then applies
the recovered FreeRTOS/task/IRQ/table names (306 functions total). To re-run the annotation
on an existing project:

```sh
ghidra-analyzeHeadless "$PWD/tools/ghidra/projects" dso510 \
  -process APP_DSO-510_V2.0.5_250114.bin -noanalysis \
  -scriptPath "$PWD/tools/ghidra/scripts" -postScript AnnotateVectors.java
```

To re-apply the recovered names:

```sh
ghidra-analyzeHeadless "$PWD/tools/ghidra/projects" dso510 \
  -process APP_DSO-510_V2.0.5_250114.bin -noanalysis \
  -scriptPath "$PWD/tools/ghidra/scripts" -postScript NameSymbols.java
```

## Next steps

Done in this round:

- [x] Recover the GPIO map (39 `gpio_init` calls), key scan table and long-press codes.
- [x] Recover the external ADC capture path (GPIOB data bus, PB8 clock, PA0 trigger,
  DMA1 C3/C5/C7, DMA2 C1/C2, TMR3/4/5/8/12).
- [x] Recover the signal-generator path (TMR6 -> DAC1/DMA2 C3, 100 samples/period).
- [x] Recover the W25Q64/SPI3 command path and the XMC/ST7789 LCD init sequence.
- [x] Recover the 240 MHz clock tree and the battery ADC channel.
- [x] Build a custom firmware image that exercises the recovered peripherals.

Still open:

1. Map the 30 display message IDs to actual screens/dialogs (xrefs to UI strings and
   `xQueueGenericSend(queue_display_events, ...)` call sites).
2. Map key handlers 1..14 to named menu actions (the physical pins are now known).
3. Reverse the exact FPGA/ADC sample-rate and trigger interleaving (the DMA/timer setup is
   recovered, but the FPGA protocol at `0x60000000` is still opaque).
4. Reverse the USB MSC / scope-data protocol (`USBFS` IRQ handler, `usb_ep_config`,
   `AT32 Disk0`).
5. Locate calibration constants and the `Waiting for automatic amplitude calibration` logic.
6. Verify the custom firmware on hardware and, if needed, recover the XMC pin mux from the
   bootloader.
