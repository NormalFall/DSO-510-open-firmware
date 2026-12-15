# Hardware test checklist

Back to [AGENTS.md](../../AGENTS.md).  Expected behaviours are in
[verified](verified.md); command details in [console](console.md).

```sh
cd custom-fw && make
make update PORT=/dev/ttyACM0        # optional: flash
```

Then, on the USB console, in this order:

1. `flash` - expect `EF4017` / `EF16`.
2. `selftest` - clock, SPI flash, battery, scope, DAC DMA (`PASS (probed)`).
3. `info` - `dma: off` after boot, `running` after `siggen sine`; heap free.
4. `battery`, `dacrate` (~100 kHz), `tasks` (7 tasks, high-water marks > 0).
5. `siggen` (state), `siggen sine`, `scope 512 100000`, `siggen off`.
   With `scope live` on (default, 15 Hz) the status page tracks the probe on
   its own: `scope live` reports a growing capture count and `last rc=0`, the
   plot follows `siggen sine`/`siggen off` within a second, and `info` shows
   the redraw cost (`redraw: ... 10 ms avg`).  The plot has a fixed vertical
   range (`0..255 cnt` uncalibrated), so an idle input is a flat line.
6. `test` - press the eight test buttons; `test key 8`; `test report`.
7. `frontend 0`, `coupling ac`, `test exit`, `help`.

With PA4 wired to the probe input, also run `test key 2` (loop test) and hold
DOWN on the test page (trigger test) - see [verified](verified.md) for the
expected shapes.

## Boot banner and update

After boot the console must print a banner ending in a line like

```text
FreeRTOS V11.1.0: N application tasks, H bytes heap free
```

The idle task is created by `vTaskStartScheduler()`, so `tasks` later lists one
more task than this line, and `info` reports a slightly smaller free heap.  The
LCD header reads `DSO-510 RTOS`.  An in-app update must re-enumerate the CDC
device within a few seconds - if it does not, the `CONTROL.SPSEL` hand-over is
broken.

## Screenshot

Either page, from the host (needs pyserial):

```sh
cd custom-fw
python3 tools/screenshot.py --port /dev/ttyACM0 -o page.png
```

## GUI preview without the scope

`tools/gui_preview.py` links the real `gui.c`/`font_spleen.c` against a host C
compiler, draws the library sample screen and writes a PNG.  Use it after any
change to text metrics, a font or the rounded-box geometry - the real pages
are laid out with those numbers, so check the sample and then the scope:

```sh
cd custom-fw
make preview          # build/gui-preview.png (needs nix shell nixpkgs#gcc)
```

## Battery reader

Finds the CDC port itself, follows re-enumeration and checks formulas, table,
freshness, min/max and that `info`/`selftest`/`tasks` agree:

```sh
cd custom-fw
python3 tools/test_battery.py --port auto
python3 tools/test_battery.py --port auto --flash build/dso510-custom.bin
```

Run the `--flash` form twice in a row when touching the ADC init: the second
flash exercises the "ADC already running from the previous image" path that
broke the calibration once.
