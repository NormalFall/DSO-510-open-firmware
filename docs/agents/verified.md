# What is verified on hardware

Back to [AGENTS.md](../../AGENTS.md).  Behavioural statements only - image sizes
and hashes come from `make report`.

## Boot / update / console

- The FreeRTOS image boots from the vendor IAP and enumerates as a CDC device
  (`2e3c:5740`); the LCD shows the status page with a `DSO-510 RTOS` header.
- `flash` returns `0xEF4017` / `0xEF16`; `selftest` reports clock, SPI flash
  and scope PASS; `info` reports `dma: running` after a generator command;
  `dacrate` matches the TMR6 update rate (~100 kHz).
- The in-app updater works end to end and the device re-enumerates within a few
  seconds, in both directions (RTOS image <-> bare-metal helper image).  This
  exercises the `CONTROL.SPSEL` hand-over for old and new images.
- The status page keeps the scope live: with `scope live` on (default, 15 Hz)
  the preview capture counter grows by ~15 per second, the plot and the
  min/max/trigger/samples numbers follow the probe (generator off <-> sine,
  front-end range 1 <-> 8) within one period, and `scope live` reports
  `last rc=0`.  The preview pauses on the test page (counter frozen, the page
  still redraws once per second) and resumes on `test exit`; an explicit
  `scope <n>` capture still prints exactly the requested capture with the
  preview running.
- One live update (page draw + framebuffer flush) takes ~10 ms, reported by
  `info` as `redraw: <frames>, 10 ms avg, 16 ms max`.  Throttled over 5 s the
  delivered update rate is ~14/s at the default 15 Hz, ~18/s at 20 Hz and
  ~26/s at 30 Hz - i.e. the ceiling is the redraw, not the capture (512
  samples at 100 kHz = ~5 ms).
- The plot is never auto-scaled: with the probe uncalibrated the caption reads
  `0..255 cnt` and an idle input is a flat line at mid-height instead of a
  screen full of noise; a calibrated capture would read plus/minus half of
  `full_scale_mv` and stay put between captures.

## Signal generator

- The DAC DMA path (TMR6 -> DMA2 C3 -> DAC1) is live and produces the 1 kHz
  sine on PA4 instead of the software fallback.  **PA4 is silent after boot**:
  nothing starts the generator until a console command (`siggen ...`,
  `sine on`) or the test page's loop test asks for it, and `siggen off` stays in
  effect until the next reboot (settings are RAM-only, there is no saved on/off
  state).  The status page shows `DMA off` (grey) until the generator runs.
- `selftest` starts the generator, checks that DMA2 C3 moves samples and
  restores the on/off state (`dac dma : PASS (probed)`); `dacdbg`/`dacrate`
  restore it too.
- Loopback with PA4 wired to the probe input (probe tip on the DAC output,
  ground to board ground): the `square` duty measures exactly 20/50/80 %,
  `saw` ramps, `full` shows two humps per period, `half` a hump plus a flat
  half, `lorentz` one narrow peak, `sink` a 20 % pulse, `revstep` four
  descending levels.  10 kHz and 20 kHz read back as 10.16 kHz / 19.92 kHz
  (the 100 Hz and 1 kHz estimates are dominated by zero-crossing quantisation).
- Amplitude is steady (2900 mVpp -> 136 counts p-p at range 1, +/-1 over 30 s)
  and linear from 1 Vpp up.  The unbuffered DAC output (D1OBDIS, same as stock
  `FUN_0801B8DC` 0x1007) delivers roughly 78 % of the programmed amplitude into
  the front end, and **enabling the internal buffer halves it** (70 counts for
  the same setting), so keep `D1OBDIS` set.
- Amplitudes below ~1 Vpp disappear under the front end's ~40 counts p-p noise
  floor on the more attenuated ranges, so probe calibration should stay at
  range 1/5.

## Test pages

- **Trigger test (DOWN)** passes on the loopback wiring: with a 1 kHz / 20 %
  square it finds the rising edge, the next rising crossing exactly one period
  (100 samples) later, the falling edge one high time (~20 samples) later, and
  nothing when the level is pushed above the top or below the bottom.
- **Loop test (RUN)** passes 8/8 on that wiring, repeatedly (14 runs back to
  back in the tightened form), and survives the AC-coupled baseline drift
  between cases.  The period check is the only timing one: 100 samples per
  upward crossing at 1 kHz (50 for the full wave's two humps).  `half` and
  `lorentz` are separated by the share of samples in the top quarter (~22 % vs
  ~12 %, stable across runs), not by `mode` (printed, not checked).
  `test key 2` runs the whole test from the console and `test report` prints the
  checklist with the failing check (`sine FAIL (crossings out of window)`).
- The interactive page renders (header `DSO-510 TEST`), the 4x2 button grid
  (RUN..LEFT; PWR excluded, it powers the device off) lights up as presses
  arrive, the probe-calibration wizard starts once OK has been held for
  `KEY_HOLD_MS` (2 s; a tap only counts for button coverage) and reports
  FAIL/PASS from real captures, and both `test exit` and the physical MODE+OK
  chord return to the status page unchanged.  `shot` + `tools/screenshot.py`
  reproduce both pages pixel-exactly - how the layout was checked without a
  camera.

## Analog front end, coupling, calibration

- With the probe on the CAL output the scope sees a 1 kHz square wave and the
  ten range codes produce the attenuation ladder in [hardware](hardware.md).
  Without `frontend_init()` the input floated (mean ~18, no signal).
- `coupling dc` sets PC5 high and DC-couples the input; `coupling ac` (boot
  default) restores the AC-coupled baseline.  Measured on the DAC loopback
  (1 kHz / 20 % / 2900 mVpp square, range 1): AC reads min 100 / mean 130 /
  max 242 counts, DC shifts the waveform up (min 136 / mean 162, clipping at
  255).
- The capture pipeline applies the calibration: before a measurement `scope`
  dumps raw counts (`min=80 max=192 unit=counts`); after it the same signal
  comes back as millivolts (`min=-1500 max=1681 unit=mV`, bias removed) and the
  status page plots it with its `[mV]` caption.
- Probe calibration auto-ranges and reports PASS with
  `173 counts p-p at 3000 mVpp -> 17.3 mV/count, 4421 mV full scale` (range 1)
  when the probe is on the CAL output.

## Battery

- ADC1 channel 13 (PC3) converts once per second, the count is stable to about
  +/-1 count, a full pack maps to ~4.18 V, the `house` task owns the ADC,
  `selftest` reports the capacity table PASS, and the GUI shows a `Batt` row.
- An in-app update over an image that was already sampling the ADC no longer
  breaks the calibration (it did before `battery_init()` was made to reset the
  converter).
