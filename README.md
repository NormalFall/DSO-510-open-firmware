# DSO-510 reverse engineering and custom firmware

This repository reverse-engineers the FNIRSI DSO-510 handheld oscilloscope
(AT32F403AVGT7) and provides:

- recovered memory, GPIO and peripheral maps;
- a reusable board library and a FreeRTOS-based demo firmware in `custom-fw/`;
- a USB CDC console and an in-app firmware updater designed for fast,
  scriptable development.

Details:

- `docs/REVERSE_ENGINEERING.md` — full reverse-engineering report and recovered memory map.
- `docs/notes/peripheral-layout.md` — hardware/peripheral reference.
- `custom-fw/README.md` — build, library API, console commands, updater.
- `AGENTS.md` — technical invariants and workflows for coding agents.

## Repository layout

```text
custom-fw/          custom firmware, library, USB CDC, updater, host tools
firmware/stock/     original vendor application image (recovery)
firmware/dumps/     bootloader dump used for RE
docs/               reverse-engineering report and recovered notes
tools/re/           GPIO/peripheral/vector/disassembly scripts
tools/ghidra/       Ghidra scripts and the pre-analyzed project
vendor/             vendored AT32 SVD/headers
build/              generated analysis artifacts (ignored)
```

## Safety: bootloader and settings page

The vendor bootloader and settings are **read-only** for this project:

| Region | Address |
| --- | --- |
| Vendor bootloader | `0x08000000..0x08006FFF` |
| Settings / upgrade flag | `0x08006000..0x08006FFF` |
| Application | `0x08007000..0x0804C480` |

- Never erase or program the bootloader or settings page.  The vendor IAP is
  the recovery path and must stay intact.
- The in-app updater writes only the application area.  Keep it that way.
- Keep a copy of the original
  `firmware/stock/APP_DSO-510_V2.0.5_250114.bin` so the stock firmware can be restored.
- To recover, power off, hold **OK**, press **Power**, then copy a firmware
  image to the `Msc iap` volume.  If the power button is unresponsive,
  disconnect battery/USB and try again.

The flag at `0x08006800` is the bootloader’s “upgrade complete” marker, not an
IAP request flag.  Clearing it does not make the bootloader stay in IAP.

## Quick build and update

```sh
nix develop

cd custom-fw
make
make report   # image size, SHA-256, sections, .ramfunc range, free RAM
make update PORT=/dev/ttyACM0
```

The updater streams a CRC32-checked image over USB CDC, stages it in the
W25Q64, and programs only the application region.  See
`custom-fw/README.md` for the protocol and recovery details.

## Documentation conventions

Prose is deliberately free of build outputs, so a normal commit does not have
to touch the docs:

- **Values that change per commit** (image size, SHA-256, section sizes,
  `.ramfunc` range, free RAM) come from `cd custom-fw && make report`.
- **Runtime values** (free heap, task stack high-water marks, DAC DMA rate,
  flash ID) come from the console: `info`, `tasks`, `dacrate`, `flash`.
- **Only stable facts are written down**: hardware addresses and pin maps,
  the external reference artifacts in `firmware/`, protocol constants and the
  safety policy above.
- The console command reference lives in `custom-fw/README.md`; the runtime
  truth is the `help` command.

`AGENTS.md` repeats this rule for coding agents.

## Licensing

The custom firmware is provided as-is.  It links FreeRTOS-Kernel
(MIT-licensed, vendored in `custom-fw/third_party/freertos/`), the bundled 5×7
font is BSD-licensed (Adafruit-GFX), the AT32 USB device library is
BSD-3-Clause and the CMSIS headers are Apache-2.0.  See
`custom-fw/THIRD_PARTY.md`.
