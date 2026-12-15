# Custom firmware for the FNIRSI DSO-510

An open-source firmware for the FNIRSI **DSO-510** pocket oscilloscope. It is
built on a full reverse-engineering of the device: the firmware reuses the
scope's existing hardware (the same screen, keys and USB port) and runs a
modern FreeRTOS system with a serial console, a working signal generator, an
oscilloscope capture pipeline and a safe in-app updater.

> **⚠️ Very early stage: read this first**
>
> This project is **pre-alpha**. The firmware is a *hardware exploration
> image*, **not** a replacement oscilloscope application: there is no
> measurement interface, no trigger menu and no settings yet. It is a proof
> that the reverse-engineered hardware map is correct, and a starting point
> for building one.
>
> - Verified on a single DSO-510 unit; other hardware revisions may differ.
> - Expect rough edges and changes without notice.
> - Use it at your own risk; nothing here is warranted for any purpose.
>
> The one thing it gets right from the start is safety: the install is
> non-destructive and **you can always flash the original firmware back**
> (see below).

## Why it is safe to try

### Non-destructive

The custom firmware only replaces the *application* of the device. The
vendor bootloader, the settings page and everything else on the chip are left
exactly as they are.

### The original bootloader stays intact, so you can go back at any time

FNIRSI's built-in update loader is never modified, so the scope's factory
recovery path keeps working forever. In practice that means:

- **If you change your mind, the original firmware comes back at any time.**
  The stock image is stored in this repository
  (`firmware/stock/APP_DSO-510_V2.0.5_250114.bin`). Re-flash it with the same
  simple USB-disk procedure as the custom one, and the device is back to
  exactly how it was out of the box.
- **Even a completely dead firmware is recoverable.** If the custom firmware
  ever fails to start, hold **OK** and press **Power**: the scope appears as a
  USB drive, you copy an image to it, done. No programmer, no special tools,
  no bricked hardware.
- **Updates don't need the USB disk at all.** Once the custom firmware runs,
  it can update itself over the USB console in a couple of seconds
  (`make update`), without touching the bootloader either.

## What it does today

- **Boots from the stock bootloader** and shows a status page on the 320×240
  screen; all nine keys are working, and the power key really powers off.
- **Serial console on the scope's USB port**: open it with any terminal
  program (`/dev/ttyACM*`, 115200 8N1) and type commands to inspect and drive
  the hardware: `help` lists them all.
- **Signal generator**: eight waveforms (sine, square, full/half wave,
  reverse step, sawtooth, Lorentz, sink pulse) with frequency, amplitude and
  duty control on the probe output, produced by hardware (timer + DMA) and
  supervised by its own task, not by busy-waiting in software.  It stays
  silent until you start it (`siggen sine`, `sine on`) or run the test page's
  loop test, so PA4 is not driven just because the scope is on.
- **Oscilloscope capture**: samples the external ADC bus through a timer and
  DMA and streams the trace as CSV over the console, ready to plot.
- **Runs on FreeRTOS**: a proper real-time kernel with separate tasks for
  console, scope, keys, signal generator and the display, instead of one big
  super-loop.
- **Self-updating**: verified end-to-end in both directions (custom firmware
  ↔ original-style image), so the recovery path is exercised, not assumed.

The goal is to grow this into a real, open replacement for the vendor
application (measurement UI, hardware triggering, signal-generator menus and
settings) on top of the already-verified hardware map.

## Controls

The DSO-510 has nine buttons: eight on the front panel plus a three-way
**wheel** across the top edge of the case.  The wheel turns left and right and
can be pushed in; the firmware sees it as three ordinary keys (`LEFT`,
`RIGHT` and `OK`), so nothing about it is special in software.

```text
        top edge:   [ LEFT < ( OK ) > RIGHT ]   <- wheel

        front:      +----------------+  AUTO
                    |                |  MODE
                    |    screen      |  UP   ▲
                    |                |  DOWN ▼
                    +----------------+  RUN
        PWR  <- power key, bottom left of the screen
```

| Key code | Label | Where | Port pin | Stock long code |
| --- | --- | --- | --- | --- |
| 1 | `PWR` | front panel, bottom left of the screen (the small black notch) | PD2 | 0x0A |
| 2 | `RUN` | front panel, bottom of the right column | PC9 | 0x0B |
| 3 | `UP` | front panel, arrow up | PC7 | – |
| 4 | `DOWN` | front panel, arrow down | PC8 | – |
| 5 | `MODE` | front panel, middle of the right column | PC6 | 0x0C |
| 6 | `AUTO` | front panel, top of the right column | PD13 | 0x0D |
| 7 | `RIGHT` | top wheel, turn right | PB15 | – |
| 8 | `OK` | top wheel, push in | PB14 | 0x0E |
| 9 | `LEFT` | top wheel, turn left | PB13 | – |

`PWR` turns the unit off (the firmware drives the power-hold line PD3 low).
Holding any other key for three seconds runs the long-press reset escape; on
this board the soft reset drops PD3 and powers the unit off, so press PWR to
bring it back.  Holding `OK` while powering on is the recovery path into the
vendor bootloader.  The custom
firmware prints the button *names* (`OK`, `MODE`, ...) on the LCD and on the
console - the mapping lives in `key_name()` in
[`custom-fw/src/dso510/dso510.c`](custom-fw/src/dso510/dso510.c).

## Getting started

The short version. Per-distro toolchain instructions and the full step-by-step
live in [`INSTALLATION.md`](INSTALLATION.md); the console command reference
lives in [`custom-fw/README.md`](custom-fw/README.md).

1. **Build it.**

   ```sh
   nix develop            # toolchain (or install arm-none-eabi-gcc + make)
   cd custom-fw && make   # -> build/dso510-custom.bin
   ```

2. **Enter IAP mode with the keys.** Power the scope off, **press and hold
   OK**, then press **Power**. A USB mass-storage volume appears when you
   plug the cable in.

3. **Copy the firmware** to that volume (a normal file copy) and keep holding
   OK until it reboots:

   ```sh
   ./custom-fw/flash.sh   # or: cp custom-fw/build/dso510-custom.bin /media/you/IAP/
   ```

That's it. The scope boots the custom firmware and the USB console appears.
To go back to the original firmware: same three steps, but copy
`firmware/stock/APP_DSO-510_V2.0.5_250114.bin` instead.

## What's in this repository

```text
custom-fw/          the firmware: FreeRTOS app, hardware drivers, USB console,
                    updater, and host tools
firmware/stock/     the original vendor firmware (your way back)
firmware/dumps/     the bootloader, dumped for reverse engineering
docs/               the reverse-engineering report and recovered hardware notes
tools/              analysis scripts and the pre-analyzed Ghidra project
```

Documentation:

- [`INSTALLATION.md`](INSTALLATION.md): per-distro toolchain setup,
  step-by-step first install, and how to flash the original firmware back.
- [`custom-fw/README.md`](custom-fw/README.md): building, the console
  command reference, the updater protocol, recovery details. Start here.
- [`docs/REVERSE_ENGINEERING.md`](docs/REVERSE_ENGINEERING.md): how the
  hardware map was recovered.
- [`AGENTS.md`](AGENTS.md): technical invariants for contributors and coding
  agents; the detailed notes live in [`docs/agents/`](docs/agents/).

## Goals

1. **Feature-complete with the original firmware.** The end goal is a 1:1
   replacement for the vendor application: every feature of the stock
   DSO-510 firmware, re-implemented openly on the recovered hardware map.
2. **A usable USB oscilloscope.** Expose the measurement front end over USB so
   the DSO-510 can be used as an external oscilloscope directly from the
   host.

## Licensing

This project is licensed under the **GNU Affero General Public License,
version 3 (AGPL-3.0)** — see [`LICENSE`](LICENSE) for the full text. In short:
if you distribute a modified version, or run it as a network service, you must
make the corresponding source available under the same terms. The AGPL is what
keeps an open re-implementation of this hardware open.

The custom firmware is provided as-is, without warranty. It is built on
FreeRTOS (MIT), the Spleen bitmap fonts (BSD-2-Clause), the Artery USB device library
(BSD-3-Clause) and CMSIS headers (Apache-2.0); those third-party parts stay
under their own licenses — see `custom-fw/THIRD_PARTY.md`. The vendor firmware
in `firmware/` belongs to FNIRSI/Artery, is **not** covered by the AGPL, and is
kept only as a recovery artifact and reverse-engineering input.
