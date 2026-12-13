# AGENTS.md — FNIRSI DSO-510 reverse engineering / custom firmware

Project goals, the bootloader/settings safety policy, and user-facing usage
are in `README.md`.  This file records the technical invariants and workflows
specific to coding agents.

## Current known-good state

- Custom app runs from `0x08007000`.
- USB CDC console works: USB ID `2e3c:5740`, Linux `/dev/ttyACM*`, 115200 8N1.
- `flash` reports `JEDEC ID: 0xEF4017`, `MID/Dev: 0xEF16`.
- `selftest`: clock PASS, SPI flash PASS, scope PASS.
- In-app updater works end-to-end (staged the image, CRC32, programmed app
  region, rebooted, USB re-enumerated).
- Current built image: `custom-fw/build/dso510-custom.bin`
  SHA-256 `e159d61411334d25b317490fe6f1e929ab088019e9b48ebf1117df789469d508`
  (26180 bytes = 0x6644, **not** padded to the stock 0x45480 size).
- ELF: text 25772, data 408, bss 157640.
- Original stock app: `firmware/stock/APP_DSO-510_V2.0.5_250114.bin`,
  size 0x45480, base 0x08007000,
  SHA-256 `0afd2b1153f66920edfe763f714e3455751ee4d326d6dc852082a8e5c9394d28`.
- Bootloader dump: `firmware/dumps/bootloader.bin` (0x08000000..0x08006FFF, 28672 bytes,
  SHA-256 `92e35229490f74b86563c025729821898f06a372b69d9ac50d56ffc57e38a545`).

## Agent-specific invariants

- Do not re-add padding of the image to the stock `0x45480` size.  Neither the
  bootloader (`firmware/dumps/bootloader.bin`) nor the updater looks at the
  image length, so the unused flash tail is intentionally left as-is.
- Do not re-add the old experimental `boot*` / `reset*` commands.  They hung
  the device repeatedly and were removed.  Use the updater or physical OK.
- The vendor IAP flag at `0x08006800` (`0x41544B38`) is **not** the boot
  decision.  Clearing it will not make the bootloader stay in IAP.
- Keep the W25Q64 IOMUX remap and reset sequence; without them the external
  flash reads `0x000000`.
- Keep `ram_program_app` self-contained in `.ramfunc` (raw SPI3/GPIO/flash
  registers only, no calls into flash).
- The updater must remain limited to the application area.  The project-wide
  policy is in `README.md`.

## Quick start

```sh
cd /home/normal/Code/DSO510

# enter the toolchain/RE environment (arm-none-eabi-gcc, ghidra, pyghidra, ...)
nix develop

cd custom-fw
make                 # build/dso510-custom*.bin/.hex/.elf
make update PORT=/dev/ttyACM0
# or: python3 tools/update.py --port /dev/ttyACM0 build/dso510-custom.bin
```

Nix build from the repository root:

```sh
nix build .#custom-fw
```

## Flashing / updating

### Recommended: in-app USB CDC updater

The app receives the image over USB CDC, stages it in the W25Q64 at
`0x400000`, verifies CRC32, validates the vector table, then a RAM-resident
routine erases/programs only `0x08007000..0x0800D800` (the image, rounded up to
2 KiB) and jumps to the new app.

```sh
cd custom-fw
make update PORT=/dev/ttyACM0
```

Host script: `tools/update.py`.  It sends the image exactly as built (no
padding) as `update <len> <crc32>` followed by the binary, rejecting images
outside 4 KiB..`0x45480`.  It needs `pyserial`
(`python3 -c 'import serial'`; in Nix:
`nix shell nixpkgs#python3Packages.pyserial`).

- Staging area: W25Q64 `0x400000..0x445000`.
- The stock IAP volume FAT/directory and `Ready.TXT` are at the start and are
  not touched, but files stored in the staging range may be overwritten.
- If an update is interrupted, hold **OK + Power** to enter the vendor IAP and
  copy a recovery image.
- `flash` must report `0xEF4017`; if it reports `0x000000`, the SPI3 remap or
  W25Q reset is broken.

### Fallback: vendor IAP

1. Power off.
2. Hold **OK**, press **Power**.
3. Connect USB; a `Msc iap` volume appears.
4. Copy `build/dso510-custom.bin` to it.
5. Keep OK held until the update finishes.

`custom-fw/flash.sh` and `tools/watch_iap.sh` help with this.  The physical key
path is always available if the app is bricked (unless the device is hung so
hard that the power button does not respond; then disconnect battery/USB).

## Key hardware / memory facts

- MCU: AT32F403AVGT7, Cortex-M4F.
- Clock: HEXT 8 MHz /2 × 60 = 240 MHz; AHB 240; APB1/APB2 120.
- USB clock: HICK 48 MHz (`CRM_MISC3` bits 8/9), ACC trim 7980/8000/8020.
- RAM: 0x20000000, 224 KiB; stack top `0x20038000`.
- LCD: ST7789-class 320×240, 16-bit, XMC bank1:
  - command `0x6001FFFE`
  - data `0x60020000`
  - XMC `BK1CTRL1=0x5010`, `BK1TMG1=0x02020424`,
    `BK1TMGWR1=0x02020202`, `EXT1` low byte 0x08.
- W25Q64 8 MiB on SPI3:
  - SCK PC10, MISO PC11, MOSI PC12, CS PD12.
  - **IOMUX remap required:** `CRM_APB2EN` IOMUX clock + `IOMUX[0x28]`
    bits 24:25 = 3.
  - After the bootloader uses its virtual disk, issue W25Q reset
    0xAB (release power-down), 0x66 (enable reset), 0x99 (reset).
- External ADC: 3PA1030 parallel data PB0–PB7, sample clock PB8 (TMR4_CH3),
  trigger PA0 (EXINT0).
- Keys: K1 PD2, K2 PC9, K3 PC7, K4 PC8, K5 PC6, K6 PD13, K7 PB15, K8 PB14,
  K9 PB13.  Codes 1..9; long press 0x0A..0x0E.
- Buzzer: TMR11 CH1 (PB9).  Stock default is silent; `backlight_init()` sets
  `TMR11->C1DT = 0`.
- Charger/USB detect: PA8, **active low** (`GPIOA.IDT bit 8 == 0` means
  present/charging).
- Power hold: PD3 (driven low by `power_off()`).

## Bootloader facts (from `firmware/dumps/bootloader.bin`)

- Base 0x08000000; app base 0x08007000; settings page 0x08006000.
- The bootloader’s IAP entry check is at `0x080027F4`:

  ```c
  if ((GPIOD->idt & 0x6D72) == 0x6D72)
      jump_to_app(0x08007000);
  else
      stay in IAP;
  ```

  The update key is PD13 (K6/OK), included in mask `0x6D72`.
- The flag at `0x08006800` is only written after a successful update to mean
  “upgrade complete”; it is **not** read to decide boot vs IAP.
- Software attempts to drive PD13 low and jump to the bootloader failed because
  the bootloader’s GPIO init writes the set/reset register and drives PD13 high
  again; locking the config is not enough.  Do not repeat those experiments.
- The IAP bootloader uses the W25Q64 as its virtual FAT disk, which is why the
  W25Q state must be reset when the app starts.

## Firmware architecture / files

```text
custom-fw/
  include/dso510.h             public board API
  include/dso510_regs.h        minimal AT32 register map
  include/dso510_gui.h         GUI API
  include/dso510_update.h      updater API
  include/usb_serial.h         USB CDC console API
  src/dso510.c                 clocks, GPIO, UART, SPI3/W25Q, LCD, keys,
                               DAC, buzzer, charger, internal flash, reset
  src/dso510_scope.c           external ADC capture via TMR4 + DMA1 C7
  src/dso510_gui.c             320×240 framebuffer, text, bars, plot
  src/font5x7.c                Adafruit-GFX 5×7 font (BSD)
  src/usb_serial.c             USB CDC-ACM console (AT32 USB stack)
  src/dso510_update.c          W25Q staging + CRC32 + RAM programmer
  src/main.c                   console, UI, demo commands
  src/startup.c                vector table (includes USB IRQ 20)
  src/reset.S                  SP, data/bss/ramfunc copy, FPU, VTOR
  third_party/at32usb/         vendor USB device/CDC stack + CMSIS
  tools/update.py              host updater
  tools/watch_iap.sh           wait for Msc iap volume
  tools/scope_plot.py          CSV scope plotter
```

Important linker/startup details:

- App link base `0x08007000`; vector table at the start.
- `.ramfunc` is linked at RAM `0x20000198..0x20000468` and copied from flash
  by `reset.S`.  It contains `ram_program_app`, which must not call any
  flash-resident function.  It only uses raw SPI3/GPIO/flash registers.
- BSS starts after `.ramfunc`; the GUI framebuffer is ~153 KiB, total BSS
  ~157 KiB.
- `.noinit` holds the boot counter shown in the LCD header as `boot N`.

## Console commands

```text
help        command list
info        uptime, last key, charger, DMA state
flash       read W25Q64 JEDEC/MID (must be EF4017/EF16)
keys        raw state of keys 1..9
lcd         re-init LCD and redraw the status page
sine on     start DAC sine
sine off    stop DAC sine
buzzer off  silence the buzzer
scope [n] [hz]  capture external ADC and print CSV
selftest    run peripheral checks
off         power off (PD3 low)
iap hold    reset and wait for OK-held (physical key fallback)
iapflag     show the bootloader flag at 0x08006800
dump [a] [n] hex dump internal flash (default 0x08000000 0x7000)
locktest    verify PD13 GPIO write-protect behavior (diagnostic)
update <len> <crc32>  stage and program a new app image
```

The console is available on USB CDC (`/dev/ttyACM*`, 115200 8N1) and on
USART1 PA9 TX / PA10 RX.  `uart_putc` writes to both.

## Debugging notes / gotchas

- If `flash` returns `0x000000`, check:
  1. `CRM_APB2EN` IOMUX clock enabled;
  2. `IOMUX[0x28]` bits 24:25 = 3;
  3. W25Q reset sequence 0xAB/0x66/0x99.
- `uart_puts` adds `\r` before `\n`; strings that already contain `\r\n`
  produce `\r\r\n`.  Harmless, but avoid double CR in new code.
- The USB CDC TX/RX rings are in `usb_serial.c`; `usb_serial_poll()` must be
  called from the main loop.  The updater drains USB RX directly with
  `usb_serial_getc()`.
- `system_reset()` / `NVIC_SystemReset()` is the official CMSIS path, but a
  soft reset after full app init did not reliably re-enumerate USB in testing.
  Prefer the updater’s jump-to-new-app path or physical OK+Power.
- The updater’s RAM programmer verifies each word after writing; on failure it
  loops.  Recover via physical IAP.
- Do not use `locktest` to drive PD13 low for IAP; the bootloader’s pull-up
  write overrides it.

## Ghidra / RE workflow

- App project: `tools/ghidra/projects/dso510.gpr`, program
  `firmware/stock/APP_DSO-510_V2.0.5_250114.bin`, base **0x08007000**.
- Bootloader dump: `firmware/dumps/bootloader.bin`, base **0x08000000**.  Import into a
  separate Ghidra project (e.g. `/tmp/ghidra-boot`) if needed.
- Helpful scripts:
  - `tools/ghidra/scripts/DecompileAt.java <addr...>`
  - `tools/ghidra/scripts/ListFuncs.java`
  - `tools/ghidra/scripts/NameSymbols.java`
  - `tools/ghidra/scripts/AnnotateVectors.java`
- Example:

  ```sh
  ghidra-analyzeHeadless "$PWD/tools/ghidra/projects" dso510 \
    -process APP_DSO-510_V2.0.5_250114.bin -noanalysis \
    -scriptPath "$PWD/tools/ghidra/scripts" \
    -postScript DecompileAt.java 0x080290f8
  ```

- `docs/notes/peripheral-layout.md` is the recovered hardware map.
- `docs/notes/peripheral-access.txt` is the SVD-annotated register-access list.
- `docs/REVERSE_ENGINEERING.md` is the top-level RE/build report.

## Testing checklist

```sh
# build
cd custom-fw && make

# optional: flash via updater
make update PORT=/dev/ttyACM0

# on the USB console
flash          # expect EF4017 / EF16
selftest       # clock, SPI flash, scope
info
help
```

A successful in-app update prints:

```text
update: OK, programming internal flash...
```

then USB disconnects and re-enumerates as `2e3c:5740`.

## Licensing / third-party

- `src/font5x7.c`: Adafruit-GFX classic 5×7 font, BSD.
- `third_party/at32usb/`: Artery AT32F403A/407 USB device library, BSD-3-Clause.
- CMSIS Core headers: Apache-2.0.
- See `custom-fw/THIRD_PARTY.md`.
