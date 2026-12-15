# AGENTS.md — FNIRSI DSO-510 reverse engineering / custom firmware

Project goals, the bootloader/settings safety policy and user-facing usage are
in `README.md`; the console reference is `custom-fw/README.md`.  This file is the
entry point for coding agents; the details live in `docs/agents/`.

## Documentation conventions

Never write build output into prose.  Anything that changes with a commit is
**generated** or **measured** instead:

| Fact | How to get it |
| --- | --- |
| image size, SHA-256, text/data/bss, `.ramfunc` range, free RAM | `cd custom-fw && make report` |
| free heap, DMA state | console `info` |
| per-task stack high-water marks | console `tasks` |
| DAC DMA request rate | console `dacrate` |
| peripheral sanity | console `selftest`, `flash` |

So after a change, do **not** edit numbers in `README.md`, `custom-fw/README.md`
or the docs here: run `make report` and put the numbers in the commit message or
the review thread if they matter.  Only these values are written down
permanently:

- stock app `firmware/stock/APP_DSO-510_V2.0.5_250114.bin`, 0x45480 bytes at
  base 0x08007000, SHA-256
  `0afd2b1153f66920edfe763f714e3455751ee4d326d6dc852082a8e5c9394d28`.
- bootloader dump `firmware/dumps/bootloader.bin` (0x08000000..0x08006FFF,
  28672 bytes), SHA-256
  `92e35229490f74b86563c025729821898f06a372b69d9ac50d56ffc57e38a545`.
- Hardware/register facts (pins, bases, magic values) - see
  [hardware](docs/agents/hardware.md).
- The console command reference is `custom-fw/README.md`; the runtime truth is
  the `help` command.

How to add notes is in [documentation](docs/agents/documentation.md): this file
stays an index, and every fact has one home.

## Where to look

| File | Contents |
| --- | --- |
| [docs/agents/build.md](docs/agents/build.md) | quick start, `make report`, Nix build, in-app updater, vendor IAP fallback |
| [docs/agents/architecture.md](docs/agents/architecture.md) | source and task layout, linker/startup details |
| [docs/agents/rtos.md](docs/agents/rtos.md) | SysTick/vectors/SP hand-over, peripheral ownership, locking, stack budget |
| [docs/agents/input.md](docs/agents/input.md) | input service, hold/long-press policy, PWR, page switching |
| [docs/agents/test-pages.md](docs/agents/test-pages.md) | probe calibration, test pages, loop-test and trigger-test |
| [docs/agents/hardware.md](docs/agents/hardware.md) | pinout, clocks, LCD, W25Q64, front end, keys, battery, buzzer, bootloader |
| [docs/agents/console.md](docs/agents/console.md) | console commands that matter for agent workflows |
| [docs/agents/debugging.md](docs/agents/debugging.md) | gotchas, DMA routing, RTOS symptom guide |
| [docs/agents/testing.md](docs/agents/testing.md) | hardware test checklist |
| [docs/agents/verified.md](docs/agents/verified.md) | behaviour confirmed on the real scope (expectations) |
| [docs/agents/reverse-engineering.md](docs/agents/reverse-engineering.md) | Ghidra projects and scripts |
| [docs/agents/documentation.md](docs/agents/documentation.md) | where a new note goes, writing rules, size budgets |

## Hard rules

- Safety policy (`README.md`): the vendor bootloader, the settings page
  (`0x08006000`) and everything outside app area `0x08007000..0x08067000` are
  never written.  The updater stays limited to the application area.
- Do not re-add image padding to the stock `0x45480` size, and do not re-add the
  experimental `boot*` / `reset*` commands (they hung the device).  Use the
  updater or physical OK.
- Keep the W25Q64 IOMUX remap and reset sequence, or the external flash reads
  `0x000000`.
- Keep `ram_program_app` self-contained in `.ramfunc` (raw SPI3/GPIO/flash
  registers only, no calls into flash).
- A FreeRTOS task runs on PSP: the update hand-over must clear `CONTROL.SPSEL`
  in both `ram_program_app` and `src/reset.S`.
- Only the `console` task writes to the console; peripheral ownership and the
  ui lock rules in [rtos](docs/agents/rtos.md) are not optional.
- Third-party code stays under its own license (FreeRTOS MIT, Spleen fonts
  BSD-2-Clause, Artery USB BSD-3-Clause, CMSIS Apache-2.0); see
  `custom-fw/THIRD_PARTY.md`.

## Quick start

```sh
cd /home/normal/Code/DSO510
nix develop                 # arm-none-eabi-gcc, ghidra, pyghidra, ...
cd custom-fw
make                        # build/dso510-custom*.bin/.hex/.elf
make report                 # size/hash/sections/.ramfunc/free RAM
make update PORT=/dev/ttyACM0
```

Details, Nix build notes (`git add` new sources) and recovery:
[build.md](docs/agents/build.md).
