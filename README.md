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
make update PORT=/dev/ttyACM0
```

The updater streams a CRC32-checked image over USB CDC, stages it in the
W25Q64, and programs only the application region.  See
`custom-fw/README.md` for the protocol and recovery details.

## Licensing

The custom firmware is provided as-is.  It links FreeRTOS-Kernel
(MIT-licensed, vendored in `custom-fw/third_party/freertos/`), the bundled 5×7
font is BSD-licensed (Adafruit-GFX), the AT32 USB device library is
BSD-3-Clause and the CMSIS headers are Apache-2.0.  See
`custom-fw/THIRD_PARTY.md`.
