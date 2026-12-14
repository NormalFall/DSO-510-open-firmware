# AGENTS.md — FNIRSI DSO-510 reverse engineering / custom firmware

Project goals, the bootloader/settings safety policy, and user-facing usage
are in `README.md`.  This file records the technical invariants and workflows
specific to coding agents.

## State, build facts and documentation conventions

No build output is written into prose.  Anything that changes with a commit is
**generated** or **measured** instead:

| Fact | How to get it |
| --- | --- |
| image size, SHA-256, text/data/bss, `.ramfunc` range, free RAM | `cd custom-fw && make report` |
| free heap, DMA state | console `info` |
| per-task stack high-water marks | console `tasks` |
| DAC DMA request rate | console `dacrate` |
| peripheral sanity | console `selftest`, `flash` |

So after a change, do **not** edit numbers in `README.md`, `custom-fw/README.md`
or this file: run `make report` and put the numbers in the commit message or
the review thread if they matter.  Only these values are written down
permanently:

- Reference hashes of external artifacts (they never change):
  - stock app `firmware/stock/APP_DSO-510_V2.0.5_250114.bin`,
    0x45480 bytes at base 0x08007000,
    SHA-256 `0afd2b1153f66920edfe763f714e3455751ee4d326d6dc852082a8e5c9394d28`.
  - bootloader dump `firmware/dumps/bootloader.bin`
    (0x08000000..0x08006FFF, 28672 bytes),
    SHA-256 `92e35229490f74b86563c025729821898f06a372b69d9ac50d56ffc57e38a545`.
- Hardware/register facts (pins, bases, magic values) in the sections below.
- The console command reference lives in `custom-fw/README.md`; the runtime
truth is the `help` command.  This file only lists the commands that matter
for agent workflows (see "Console" below).

## What is verified on hardware

Behavioural statements only - no sizes, no hashes:

- The FreeRTOS image boots from the vendor IAP and enumerates as a CDC device
  (`2e3c:5740`); the LCD shows the status page with a `DSO-510 RTOS` header.
- `flash` returns `0xEF4017` / `0xEF16`; `selftest` reports clock, SPI flash
  and scope PASS; `info` reports `dma: running`; `dacrate` reports a request
  rate matching the TMR6 update rate (~100 kHz).
- The in-app updater works end-to-end and the device re-enumerates within a
  few seconds, in both directions (RTOS image <-> bare-metal helper image).
  This exercises the `CONTROL.SPSEL` hand-over for old and new images.
- The DAC DMA path (TMR6 -> DMA2 C3 -> DAC1) is live and produces the 1 kHz
  sine on PA4 instead of the software fallback; the `siggen` task supervises
  it and `siggen sine|square|full|revstep|saw|half|lorentz|sink` retunes it.
  **PA4 is silent after boot**: nothing starts the generator until a console
  command (`siggen …`, `sine on`) or the test page's loop test asks for it,
  and `siggen off`/`sine off` stays in effect until the next reboot (the
  settings are RAM-only, there is no saved on/off state).  `selftest` still
  verifies the DMA path: it starts the generator, checks that DMA2 C3 moves
  samples and puts the output back the way it found it ("dac dma : PASS
  (probed)"), and `dacdbg`/`dacrate` restore the previous on/off state too.
  The status page shows `DMA off` (grey) until the generator runs.
- The generator can be tested without extra gear by wiring **PA4 to the probe
  input** (probe tip on the DAC output, ground to board ground): `siggen`
  drives the table and `scope` captures it.  Verified through that loop: the
  `square` duty measures exactly 20/50/80 %, `saw` ramps, `full` shows two
  humps per period, `half` a hump plus a flat half, `lorentz` one narrow peak,
  `sink` a 20 % pulse and `revstep` four descending levels; 10 kHz and 20 kHz
  read back as 10.16 kHz / 19.92 kHz (the 100 Hz and 1 kHz estimates are
  dominated by zero-crossing quantisation and the front end's noise).
  Amplitude is steady (2900 mVpp -> 136 counts p-p at range 1, +/-1 over 30 s)
  and linear from 1 Vpp up; the unbuffered DAC output (D1OBDIS, same as the
  stock `FUN_0801B8DC` 0x1007) delivers roughly 78 % of the programmed
  amplitude into the front end, and **enabling the internal buffer halves it**
  (70 counts for the same setting), so keep `D1OBDIS` set.  Amplitudes below
  ~1 Vpp disappear under the front end's ~40 counts p-p noise floor on the
  more attenuated ranges, so probe calibration should stay at range 1/5.
- The test page's **trigger test (DOWN)** passes on that wiring: with the
  generator programmed to a 1 kHz / 20 % square it finds the rising edge, the
  next rising crossing exactly one period (100 samples) later, the falling edge
  one high time (~20 samples) later, and nothing when the level is pushed above
  the top or below the bottom of the waveform.  The trigger *index* moves from
  capture to capture (43, 99, ...) because the capture is free-running - the
  shape checks are the invariants, not the position.
- The test page's **loop test (RUN)** passes 8/8 on that wiring, repeatedly
  (14 runs back to back in the tightened form) and survives the AC-coupled
  baseline drift between cases.  Each waveform is checked against its own
  window table (amplitude, duty, mid-level crossings, upward-crossing period,
  flat share, bottom/top-quarter share, occupied level bins, and a rising-step
  ratio for the sawtooth), so a wrong waveform, a wrong frequency or a missing
  probe fails on the check that broke rather than on a loose threshold.  The
  period check is the only timing one: 100 samples per upward crossing at
  1 kHz (50 for the full wave's two humps).  Crossings are detected with a
  Schmitt band around the mid level; without it the sawtooth's slow edge
  picks up front-end noise and reads 12..14 crossings with a 66..100-sample
  period.  `half` and `lorentz` are the pair that needed care: their dominant
  level bin moves by 15 points depending on what the previous case left on the
  coupling capacitor, so they are separated by the share of samples in the top
  quarter instead (~22 % for the half-wave's broad arc, ~12 % for the narrow
  Lorentz peak, stable across repetitions) - that is why `mode` is printed but
  not checked.  `test key 2` runs the whole test from the console, and
  `test report` prints the per-waveform checklist with the failing check
  (`sine FAIL (crossings out of window)`).
- The battery reader is live: ADC1 channel 13 (PC3) converts once per second,
  the count is stable to about +/-1 count, a full pack maps to ~4.18 V, the
  `house` task owns the ADC, `selftest` reports the capacity table PASS, and
  the GUI shows a `Batt` row.  An in-app update over an image that was already
  sampling the ADC no longer breaks the calibration (it did before
  `battery_init()` was made to reset the converter).
- The analog front end works: with the probe on the CAL output the scope sees
  a 1 kHz square wave, and the ten range codes produce the attenuation ladder
  above.  Without `frontend_init()` the input floated (mean ≈ 18, no signal).
- Input coupling works: `coupling dc` sets PC5 high and DC-couples the input,
  `coupling ac` (the boot default) restores the AC-coupled baseline.  Measured
  on the DAC loopback (1 kHz / 20 % / 2900 mVpp square, range 1): AC reads
  min 100 / mean 130 / max 242 counts, DC shifts the whole waveform up
  (min 136 / mean 162, clipping at 255).  PC5 must be driven push-pull - the
  stock boot code configures it as an output, and the input pull used for the
  range pins does not move the coupling switch.  The probe calibration, the
  loop test and the trigger test force AC and restore the previous choice.
- The capture pipeline applies the calibration: before a measurement `scope`
  dumps raw counts (`min=80 max=192 unit=counts`); after it the same signal
  comes back as millivolts (`min=-1500 max=1681 unit=mV`, bias removed), and
  the status page plots it with its `[mV]` caption.
- The `test` page probe calibration auto-ranges and reports PASS with
  `173 counts p-p at 3000 mVpp -> 17.3 mV/count, 4421 mV full scale` (range 1)
  when the probe is on the CAL output.
- The interactive `test` page renders (header `DSO-510 TEST`), the 4x2 button
  grid (RUN..LEFT; PWR is excluded because it powers the device off) lights up
  as presses arrive, the probe-calibration wizard starts once OK has been held
  for `KEY_HOLD_MS` (2 s; a tap only counts for button coverage)
  and reports FAIL/PASS from real captures, and both `test exit` and the
  physical MODE+OK chord return to the status page unchanged.  `shot` +
  `tools/screenshot.py` reproduce both pages pixel-exactly, which is how the
  layout was checked without a camera.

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

## RTOS invariants

- The scheduler must be the only owner of SysTick after
  `vTaskStartScheduler()`.  `SysTick_Handler()` lives in `src/rtos_time.c`,
  increments the `millis()` counter, and forwards to `xPortSysTickHandler()`
  only when the scheduler is running.  Do not add a second SysTick handler or
  reprogram `SYST_RVR` from task context.
- `systick_init()` is still called during bring-up so `delay_ms()` works before
  the scheduler.  Do not remove it; without it USB/LCD bring-up delays become
  no-ops.
- `systick_init()` must also reset the *inherited* interrupt state (it does):
  clear the SysTick priority byte in `SHPR3` (`0xE000ED20`, bits 31:24) to 0
  and clear `BASEPRI`.  Reason (verified on hardware, it hung every in-app
  update before the fix): the updater jumps into `reset.S` without a chip
  reset, so the new image inherits the previous image's scheduler state.
  `xPortStartScheduler()` sets SysTick to the lowest priority (`0xFF`) and
  FreeRTOS only zeroes `uxCriticalNesting` there too (`port.c` initialises it
  to `0xaaaaaaaa`, so it is never 0 before the scheduler).  Consequently the
  *first* critical section used before `vTaskStartScheduler()` -
  `xSemaphoreCreateMutex()` in `battery_init()` is the first one - raises
  `BASEPRI` and never lowers it again.  On a cold boot that is harmless
  because SysTick's priority is still 0 (a reset value, which `BASEPRI` cannot
  mask); on a warm start it was `0xFF`, so the tick stopped and `delay_ms()`
  spun forever on a frozen `millis()`.  Symptoms: the LCD keeps the stale
  frame (`lcd_init()` blanks and re-shows the panel GRAM but the GUI never
  paints), the host sees D+ attach but never gets a descriptor, and only a
  power cycle recovers.
- Kernel-owned exceptions are routed through the names in
  `include/FreeRTOSConfig.h`:
  `#define vPortSVCHandler SVC_Handler` / `#define xPortPendSVHandler PendSV_Handler`.
  `src/startup.c` must keep vector slot 11 (`SVC_Handler`), 14
  (`PendSV_Handler`) and 15 (`SysTick_Handler`).  `xPortStartScheduler()`
  asserts the first two at boot.
- Only the `console` task writes to the consoles (UART or USB CDC).  Other
  tasks post events (`input_event_t`) or shared state; this keeps command
  output from interleaving.  The one deliberate exception is the one-shot
  `DMA2 C3 : running` / `... falling back ...` line the `siggen` task prints
  when its DMA verdict changes (it came from the `house` task before the
  generator moved into `src/dso510/siggen.c`); it is CR/LF wrapped and ends
  with a `> ` prompt.
- The `scope` task owns TMR4 and DMA1 channel 7.  Do not call
  `dso510_scope_capture()` from another task; use `app_scope_capture()`.
  Input coupling is **board level and owned by `src/dso510/scope.c`**
  (`dso510_scope_set_coupling()` / `dso510_scope_coupling()`): PC5 is driven
  low for AC (factory setting, selected by `dso510_scope_init()`) and high for
  DC, as a push-pull output.  Do not drive PC5 from another module.  The probe
  calibration, the loop test and the trigger test save the coupling, force AC
  and restore it, like they already do with the front-end range.
- The `siggen` task is what makes the signal generator usable: it calls
  `siggen_poll(millis())` every 20 ms, which verifies that DMA2 C3 is really
  moving samples and falls back to stepping the DAC from software when it is
  not, then publishes `ui_state_t.dma_ok`.  It does **not** start anything:
  the output is off until a command or the test page enables it, and
  `siggen_poll()` returns `SIGGEN_DMA_OFF` (not `SIGGEN_DMA_UNKNOWN`) while
  the output is stopped, so `-1` keeps its "still deciding" meaning.  `src/dso510/siggen.c` owns DAC1,
  TMR6 and DMA2 C3 - do not touch them elsewhere, and configure the generator
  through `siggen_set_wave()`/`siggen_set_frequency()`/`siggen_set_amplitude()`
  /`siggen_set_duty()` (safe from any task, its own mutex, never the ui lock).
  `siggen_debug_dump()`/`siggen_rate_test()` print, so the console task is
  their only caller.
- The input service (`src/input/input.c`, header `input.h`; deliberately not
  in `src/dso510/`) is the only pin poller that produces input events: every
  10 ms its task calls `keys_scan()` for debounced press edges and reads the
  raw pins (`key_is_down()`) for releases, and posts `input_event_t` items to
  one queue (`input_receive()`).  Event kinds are **edges only**: PRESS,
  RELEASE and CHORD (MODE+OK went down together).  There is no hold/long-press
  event: every event carries `down_ms` (the timestamp of the press it belongs
  to), `t_ms` (when the event was produced) and `held_ms` (the press length, 0
  for PRESS), and the live state is readable from any task with
  `input_press_ms()` / `input_held_ms()` / `input_key_down()` /
  `input_chord_down()`.  Consumers derive gestures themselves; the module
  never takes the ui lock and never redraws.  The console task is the only
  consumer: it owns the policy (page toggle, reset, test start) and all
  console output.  Do not scan the pins from the console, the GUI or the test
  page again - add an event instead.  Raw state stays readable through
  `key_is_down()` (GUI, `keys`, `selftest`) and `input_flush()` empties the
  queue between tests (`keys flush`, `test reset`, page switches).  **One
  deliberate exception:** while the generator loop test runs, the console task
  is inside `test_loop_run()`, so the run drains the queue itself
  (`test_loop_cancel_requested()` in `src/page/app_test.c`) between cases to
  keep the 16 slots from filling and to see the cancel.  It forwards PRESS
  events to `app_test_key()` (button coverage) and drops everything else on
  purpose - do not add page switches or resets there.
- **Hold and long-press are console policy, not input events.**
  `console_key_gestures()` in `src/main.c` runs on the console's 1 ms tick:
  for each key it compares `millis() - input_press_ms(key)` against
  `KEY_HOLD_MS` (2 s, `app_test_hold()`) and `KEY_LONG_MS` (3 s, reset) and
  remembers the press timestamp that already fired each gesture, so a gesture
  happens **once per press while the key is still down** and re-arms on the
  next press.  Both thresholds are skipped while `input_chord_down()` (MODE+OK)
  so holding the chord never starts a test or resets.  Keep new time-based
  gestures (hold-to-repeat scrolling, ...) in that loop and keep them
  timestamp-keyed; do not re-add a hold event to the input module.  A press
  that starts *and* ends while the console is blocked in a command (`scope`, a
  test run, the updater) never reaches that loop, so `RELEASE` runs
  `console_gesture_on_release()` and applies the same thresholds to the event's
  `held_ms` - without it a hold whose `KEY_HOLD_MS` point fell inside a capture
  was silently dropped and the button looked dead.  A `CHORD` marks both keys'
  presses as handled (it owns their holds), so releasing a long MODE+OK cannot
  fall through to "run the probe calibration".
- **PWR (K1/PD2) is not an event.**  The pin is EXINT2 (IOMUX EXINT source 3
  = port D, falling edge, NVIC IRQ 8 at priority 0).  `power_key_init()` sets
  it up but leaves the line disabled; the `input` task calls
  `power_key_arm()` only after the pin has been seen released for 20 ms, so
  the press and release bounce while powering on cannot shut the board down
  again.  `EXINT2_Handler()` does the shutdown directly and must stay
  ISR-safe: `power_off_hw()` uses raw register writes only (no
  `siggen_stop()` mutex, no console output, no kernel calls), then drives
  PD3 low and parks the CPU.  `power_off()` (the `off` command) uses the same
  path.  Do not post a power-off key event - it could be delayed by a test.
- The `house` task owns ADC1 (battery divider on PC3) and calls
  `battery_poll(millis())`; the battery service (`src/dso510/battery.c`) keeps
  the 1 s cadence and publishes a snapshot.  Do not call `battery_read()` from
  another task or from an interrupt, and do not drive ADC1/PA8 from outside
  that module - the console and the GUI read `battery_snapshot()`,
  `battery_voltage_mv()`, `battery_percent_estimate()` and
  `battery_charging()` instead.  Lock order is ui -> battery: the battery
  module never takes the ui lock, so the GUI may snapshot while drawing.
- **ADC1 state survives an in-app update** (the jump does not reset
  peripherals), so `battery_init()` must clear `CTRL1`/`CTRL2`/`STS` and let
  the converter settle before reconfiguring and calibrating.  Without that,
  re-flashing while the previous image was sampling corrupted the calibration
  on hardware: a 2.27 V input read back as 47 mV.  `battery_init()` returns
  non-zero if calibration or the priming conversion fails.
- Probe calibration state is **board-level** (`src/dso510/cal.c`), not UI state.
  The `scope` task takes a snapshot with `dso510_cal_get()`, converts the raw
  DMA buffer with `dso510_cal_apply()` and only then publishes under the ui
  lock - the calibration mutex is never held across a conversion, a capture or
  console output.  `scope_view_t` therefore carries `int16_t` samples in mV
  (`mv == 1`) or raw counts (`mv == 0`), and the test page's numbers are a
  display mirror in `ui_state_t.cal` refreshed by the gui task (lock order
  ui -> cal; the calibration module never takes the ui lock).  The calibration
  is measured with the front end forced to AC, so its `bias` is the AC-coupled
  mid-scale level: after `coupling dc` the same conversion still applies, and
  the millivolt zero stays the AC baseline (the DC level shows up as an
  offset), which is why calibrated measurements are an AC-mode feature.
- Anything that copies `scope_view_t` (~2 KiB) must use a static: the console
  task stack is 3 KiB (`cmd_scope`/`selftest` share one file-static view).
- `ui_state_t` is shared through `app_ui_lock()`/`app_ui_unlock()`.  Do not
  read or write it without the mutex.  This includes the test-page state
  (`ui_state_t.test`) and the `screen` selector.
- The button-coverage test covers keys 2..9 only (`TEST_KEY_MASK` 0x03FC);
  PWR is excluded because pressing it powers the device off, so it can never
  be part of a coverage pass.
- MODE+OK (keys 5+8) toggles the status and test pages.  The input task
  posts one CHORD event when both are down (either press order works) and the
  console skips the hold/long-press thresholds while `input_chord_down()`, so
  holding the chord never starts a test or resets the device.  The console
  handles the CHORD event and the page switch flushes the event queue.
  `app_test_active()` is true for both
  test pages, so a chord on the loop-test progress page leaves to the status
  page (a run cannot be interrupted that way - the console is inside it).
- The test page (`src/page/app_test.c`) is driven by the console task only:
  `app_test_key()` is called for PRESS (button coverage, plus the OK press
  that closes the loop-test page) and `app_test_hold()` for a RUN/OK/DOWN press
  the console has seen held for `KEY_HOLD_MS` (it runs the calibration, the
  loop test or the trigger test), and its captures go
  through `app_scope_capture()` so the `scope` task stays the only owner of
  TMR4/DMA1.  `app_test_draw()` and `app_test_draw_run()` are called from the
  `gui` task only.  Do not call `dso510_scope_capture()` directly from the test
  code, and do not run a capture while holding the ui mutex (the GUI would
  freeze).
- A hold starts the test **while the key is still down**: the console's
  gesture loop fires once per press (keyed by the press timestamp), so holding
  longer does not repeat it.  The
  action is evaluated with `test_key_action()` at that moment (a test that is
  already running is skipped) and executed by `test_key_execute()`.  On the
  test page the console ignores the long press: that page exercises the buttons,
  so the 3 s reset escape is parked there (`iap hold`, the other pages and PWR
  still work).  `test key <n>` cannot hold a physical pin, so
  `app_test_key_inject()` behaves like a completed hold and starts the test
  immediately - that is what keeps `test key 2` scriptable.
- The test page has four sections: button coverage, the probe calibration
  (OK), the generator **loop test** (RUN) and the **trigger test** (DOWN) -
  the loop test is a single summary line (`Loop test PASS/FAIL/cancelled N/8`
  + p-p); its per-waveform checklist belongs to the loop-test page and to
  `test report`, not to this page.  The loop test drives
  `siggen_*` for the eight waveforms, captures each one through
  `app_scope_capture()` and checks integer shape statistics against the
  per-waveform window table `s_loop_cases` (see the loopback bullet above).
  The windows are deliberately a range per check, not a threshold, and a
  failure names the check (`test_loop_t.why`, `LOOP_BAD_*`); when you retune
  a window, re-measure over several runs and keep the margin at a few counts.
  It parks the probe calibration for raw counts, forces front-end range 1, and
  restores the calibration, the range and the generator settings afterwards -
  keep that save/restore when touching it, and keep the checklist in
  `ui_state_t.test`
  (page state), not in the siggen module.
- The loop test has **its own page** (`APP_SCREEN_TEST_RUN`, drawn by
  `app_test_draw_run()`).  `test_loop_run()` switches to it before the first
  capture and remembers `test_loop_t.return_screen`, so the run can show
  progress at all - the console task is blocked inside the run.  When the run
  ends the page stays with the per-waveform rows and the "X/8 passed" count and
  an OK press returns to the remembered page (`test_progress_dismiss()`); while
  the run is still going that same press cancels it instead, see below
  (`test_loop_t.cancelled`).  Cancelling is still a clean abort: the front-end
  range, generator settings and probe calibration are restored and the run
  prints `loop test cancelled, N/8 waveforms measured`.  Dismissing arms
  `test_state_t.ignore_ok_hold_until` (`KEY_HOLD_MS + 500 ms`) because the
  dismissing press is still down and the console's hold policy would otherwise
  fire its `KEY_HOLD_MS` gesture two seconds
  later, which on the test page means "run the probe calibration".  Keep that
  guard when changing the page flow.  A healthy run is over in about a second,
  i.e. shorter than `KEY_HOLD_MS`, so an **OK press** cancels
  (`test_loop_cancel_requested()` takes the PRESS event it drains; it also
  checks `input_held_ms(KEY_OK)` against `KEY_HOLD_MS` for a run that drags,
  because the console's gesture loop is blocked during the run) and a cancel
  **returns to the page
  the test was started from** instead of parking on the progress page - the
  partial verdicts survive in `ui_state_t.test.loop` for `test report`.  Do not
  turn the cancel back into a hold requirement: at 2 s it can never complete
  inside a healthy run.
- The **trigger test** (`app_test_trigger_run()`, hold DOWN or `test trig`)
  is the DAC-as-trigger-source check: it saves/restores the generator, the
  front-end range and the probe calibration, programs a 1 kHz / 20 % square
  (`TEST_TRIG_DUTY`), captures once and runs the capture through
  `dso510_scope_find_trigger()` plus `trig_next_edge()` with the *mid of the
  capture* as level (the front end is AC coupled, so there is no fixed 0 V
  count).  It checks edge, next-period, high time, and that a level above the
  top / below the bottom finds nothing (`TRIG_BAD_*`, reported by
  `test report`).  Do **not** add a "the trigger index is stable" check: the
  capture is free-running (TMR4 -> DMA1 C7 over a fixed 512-sample window), so
  the crossing lands at a different sample in every record - the stock
  firmware's TMR12/EXINT0 path that would align it is described in
  `docs/notes/trigger.md`.
- `shot` holds the ui mutex for the duration of the 153600-byte dump (that is
  what keeps the framebuffer consistent) and writes the payload with
  `usb_serial_putc()` only - never through `uart_putc()`, which would block on
  USART1 for 13 s at 115200.
- The updater runs inside the `console` task (busy loop while
  `dso510_update_active()`).  `ram_program_app` still executes with
  interrupts masked (`cpsid i`) and never returns, so no kernel code may run
  while internal flash is being programmed.
- **Stack pointer hand-over is critical.**  A FreeRTOS task runs in thread mode
  on PSP; the updater's hand-over must therefore clear `CONTROL.SPSEL` before
  jumping (`ram_program_app`) and `Reset_Handler` must do the same before it
  touches a stack (`src/reset.S`).  Without this the new image runs its
  bring-up on the old task stack, inside its own `.bss`/heap, and hangs the
  moment it creates tasks.  This was observed on hardware: the device stopped
  enumerating after an in-app update until power-cycled.  Keep both halves —
  the `reset.S` half also protects images flashed by an older updater.
  After any change to the jump path, re-test an in-app update end to end.
- USB IRQ 20 is set to NVIC priority 6 (below
  `configMAX_SYSCALL_INTERRUPT_PRIORITY` = 5) and must not call FreeRTOS APIs;
  it only fills the CDC rings.
- Keep `configTOTAL_HEAP_SIZE` and the task stacks in `src/page/dso510_rtos.h`
  in sync.  `info` prints free/min-ever heap and `tasks` prints the stack
  high-water marks — check them before shrinking anything.
- `configASSERT`, the stack-overflow hook and the malloc-failed hook all halt
  the CPU after printing; they are the RTOS equivalent of a hard fault.

## Quick start

```sh
cd /home/normal/Code/DSO510

# enter the toolchain/RE environment (arm-none-eabi-gcc, ghidra, pyghidra, ...)
nix develop

cd custom-fw
make                 # build/dso510-custom*.bin/.hex/.elf
make report          # size/hash/sections/.ramfunc/free RAM + git describe
make update PORT=/dev/ttyACM0
# or: python3 tools/update.py --port /dev/ttyACM0 build/dso510-custom.bin
```

`make report` is also the answer to "what changed in the image?": run it
before and after a change instead of writing numbers into documentation.

Nix build from the repository root:

```sh
nix build .#custom-fw
```

Flake sources are filtered by the git index, so **new source files must be
`git add`ed** before `nix build`; otherwise the sandbox build fails with
`No rule to make target 'build/<new>.o'`.  Building inside the working tree
with `make` has no such restriction.

## Flashing / updating

### Recommended: in-app USB CDC updater

The app receives the image over USB CDC, stages it in the W25Q64 at
`0x400000`, verifies CRC32, validates the vector table, then a RAM-resident
routine erases/programs only the application area starting at `0x08007000`
(the image rounded up to the next 2 KiB) and jumps to the new app.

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
- **Analog front end / input divider:** PC4, PE6, PE5 and PE4 select the range;
  PC5 selects the input coupling (low = AC, high = DC; the stock app's
  `Coupling: AC/DC` item and the saved byte at `0x08006001` drive this pin).
  The range pins are high impedance, so they are driven by
  the pin *pull direction* (SCR/CLR while the pin is an input with
  pull-up/pull-down), exactly like the stock `FUN_08008834`.  PC5 is different:
  the stock boot code configures it as a push-pull output, and an input pull is
  too weak to move the coupling switch.  Range code table
  (bit3 PC4, bit2 PE6, bit1 PE5, bit0 PE4, high = pull-up):

  ```text
  code: 0    1    2    3    4    5    6    7    8    9
  bits: 1100 1000 1110 1001 1101 0000 0100 0010 0001 0101
  ```

  The default code after boot comes from the stock settings page
  (`*(uint32_t *)0x08006000 >> 16`, 0..9).  Measured with a probe on the CAL
  output (1 kHz square, 512 samples at 100 kHz, counts p-p): code 1 ≈ 173,
  0 ≈ 81, 6 ≈ 84, 7 ≈ 42, 2 ≈ 35, 8 ≈ 18, 3 ≈ 17, 4/9 ≈ 9 - five ~2x
  attenuation steps in two banks.  The firmware always starts in AC (PC5 low,
  the factory setting) and is biased at mid-scale (mean ≈ 128-132), so **DC
  levels cannot be measured** in the default mode; calibrate amplitude (Vpp),
  not a DC offset.  `coupling dc` drives PC5 high as the stock app's other
  setting does; the probe calibration and the test page force AC and restore
  whatever was selected.
- Keys: K1 PD2 (PWR), K2 PC9 (RUN), K3 PC7 (UP), K4 PC8 (DOWN),
  K5 PC6 (MODE), K6 PD13 (AUTO), K7 PB15 (RIGHT), K8 PB14 (OK),
  K9 PB13 (LEFT).  Codes 1..9; long press 0x0A..0x0E.
  **K1/PD2 is EXINT2** (IOMUX EXINTC1 bits 11:8 = 3, falling edge, NVIC
  IRQ 8) and shuts the board down from the interrupt, not through the key
  event queue.  The other keys are normal scanned GPIOs.
  `PWR` (the small black notch at the bottom left of the screen) and
  `RUN`/`UP`/`DOWN`/`MODE`/`AUTO` are front-panel buttons; `LEFT`,
  `RIGHT` and `OK` are the three-way wheel on the top edge (turn left, turn
  right, push) and are **not** an encoder - they are scanned as three ordinary
  GPIO keys, so a wheel move produces a normal press event.  The printed names
  come from `key_name()` in `src/dso510/dso510.c` (used by the LCD, `info`, `keys`,
  `selftest` and the console key events).
- Battery sense: **ADC1 channel 13 on PC3** (12-bit, 3.3 V ref on VDDA,
  ADCDIV = 2 -> 20 MHz ADC clock).  One conversion, OSN1 = channel 13,
  ordinary group, software trigger; the stock `FUN_08009408` uses the same
  channel and the capacity table in `battery_percent()`.  The stock scaling
  is `raw * 3.3 / 4095 * 2` (it doubles via `__aeabi_dadd(x, x)`), i.e. a 2:1
  divider with a 3.3 V reference = 6.6 V full scale; measured on hardware that
  reads ~8 % high (a full pack is raw ~2770, stock calls it 4.47 V).
  `BATTERY_FULLSCALE_MV` in `src/dso510/battery.h` is the measured pack voltage at
  raw == 4095 (6200 mV, from a full 1S Li-ion at 4.20 V); refine it against a
  multimeter if needed.  The stock monitor only samples while unplugged and
  forces 100 % while charging.  Measured on hardware: connecting the charger
  lifts the pack terminal voltage by about 0.1 V before any charge is added,
  which used to move the percentage by tens of points on plug/unplug.  The
  service therefore uses `battery_percent_charging()` while the sampled
  `charging` flag is set: same table applied to
  `pack_mV - BATTERY_CHARGER_OFFSET_MV` (100 mV, measured).  The rest of the
  reader is verified on hardware: stable to ±1 count, one fresh sample per
  second.
- Buzzer: TMR11 CH1 (PB9), owned by `src/dso510/buzzer.c`.  Stock default is
  silent; `buzzer_init()` sets `TMR11->C1DT = 0`, `buzzer_beep()` pulses it.
- Charger/USB detect: PA8, **active low** (`GPIOA.IDT bit 8 == 0`), read by
  `battery_charging()` in `src/dso510/battery.c`.  Measured on hardware: low
  while the charger IC is charging, high once the pack is full even with USB
  still attached - so it is a "charging" status, not raw VBUS presence.
- Power hold: PD3 (driven low by `power_off()`); PWR/PD2 EXINT2 calls the
  same `power_off_hw()` from the interrupt.  The EXINT line is released by
  `power_key_arm()` only after the pin has been seen high for 20 ms.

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
  src/dso510/                  board/library layer (self-contained modules,
                               headers next to their sources)
    dso510.h                   public board API
    regs.h                     minimal AT32 register map
    dso510.c                   clocks, GPIO, UART, SPI3/W25Q, LCD, keys, power,
                               front end, internal flash, reset
    siggen.h/.c                signal generator (board level): DAC1 on PA4,
                               TMR6 + DMA2 C3, the eight stock waveforms,
                               frequency/amplitude/duty, DMA supervisor
    buzzer.h/.c                buzzer (board level): TMR11 CH1 on PB9,
                               silent at boot, on/off/beep + the 2 kHz tone
    battery.h/.c               battery service (board level): ADC1 channel 13
                               sampling, pack mV, capacity table + charger
                               offset, PA8 charger detect, 1 s snapshot
    cal.h/.c                   probe calibration state (board level),
                               applied by the capture pipeline
    scope.c                    external ADC capture via TMR4 + DMA1 C7
    gui.h/.c                   320×240 framebuffer, text, bars, plot
    font5x7.h/.c               Adafruit-GFX 5×7 font (BSD)
    update.h/.c                W25Q staging + CRC32 + RAM programmer
  src/page/                    pages + shared UI state
    dso510_rtos.h              RTOS task layout, ui_state_t, page APIs,
                               hold thresholds (KEY_HOLD_MS/KEY_LONG_MS)
    app_debug.c                console/scope/house/siggen/GUI task bodies,
                               ui_state_t, status page
    app_test.c                 interactive test page: button coverage and
                               the probe-calibration measurement
  src/input/                   key input service (app layer, not board layer)
    input.h/.c                 10 ms scan, debounce, press timestamps,
                               PRESS/RELEASE/CHORD event queue
  include/                     kernel/USB configuration headers
    FreeRTOSConfig.h           kernel configuration (240 MHz, 1 kHz, 16 KiB heap)
    usb_serial.h               USB CDC console API
  src/                         entry point, kernel glue, console transport
    rtos_time.c                SysTick/tick hand-over, millis, delay_ms, hooks
    usb_serial.c               USB CDC-ACM console (AT32 USB stack)
    main.c                     bring-up, task creation, console commands
    startup.c                  vector table (SVC/PendSV/SysTick + USB IRQ 20)
    reset.S                    SP, data/bss/ramfunc copy, FPU, VTOR
  third_party/at32usb/         vendor USB device/CDC stack + CMSIS
  third_party/freertos/        FreeRTOS-Kernel 11.1.0 (MIT)
  tools/update.py              host updater
  tools/test_battery.py        hardware test: flash + verify the battery path
  tools/watch_iap.sh           wait for Msc iap volume
  tools/scope_plot.py          CSV scope plotter
  tools/screenshot.py          `shot` -> PNG (framebuffer over USB CDC)
```

Task layout (see `src/page/dso510_rtos.h`):

```text
console  prio 4  3 KiB    USB/USART console, updater loop (only console writer)
scope    prio 3  2 KiB    owns TMR4 + DMA1 C7, queue-driven captures
input    prio 2  1 KiB    10 ms key scan -> PRESS/RELEASE/CHORD queue
house    prio 2  1.25 KiB 1 s battery sample (ADC1)
siggen   prio 2  1 KiB    supervises DAC1/TMR6/DMA2 C3, software fallback
gui      prio 1  2 KiB    framebuffer redraw on notify or 1 s timeout
IDLE     prio 0  0.75 KiB wfi
```

Important linker/startup details:

- App link base `0x08007000`; vector table at the start.
- `.ramfunc` is linked in RAM and copied from flash by `reset.S`; the symbols
  are `_sramfunc`/`_eramfunc` (`make report` prints the current range).  It
  contains `ram_program_app`, which must not call any flash-resident
  function - only raw SPI3/GPIO/flash register access.
- BSS starts after `.ramfunc`.  It is dominated by the 320x240x2 framebuffer
  (~150 KiB) plus the 16 KiB FreeRTOS heap and the task/queue state; run
  `make report` for the current total and the remaining RAM.
- `.noinit` holds the boot counter shown in the LCD header as `boot N`
  (owned by `src/page/app_debug.c`).

## Console

The runtime truth is the `help` command; the full reference is in
`custom-fw/README.md`.  Console is available on USB CDC (`/dev/ttyACM*`,
115200 8N1) and on USART1 PA9 TX / PA10 RX (`uart_putc` writes to both).

Agent-relevant commands:

```text
info        uptime, DMA state, heap free/min-ever
tasks       7 tasks + state/prio/stack high-water marks
keys [flush]  raw pin state of each button / drop queued input events
flash       W25Q64 JEDEC/MID (must be EF4017/EF16)
selftest    clock / SPI flash / battery / scope / DAC-DMA checks (probes the
            generator path and restores its on/off state)
battery     raw ADC count, ADC-pin mV, pack mV, capacity %, charger
scope [n] [hz]  capture external ADC, prints CSV
dacdbg      TMR6/DAC/DMA2 C3 register dump
siggen [on|off|<wave> [hz] [mVpp] [duty]]
                signal generator state / configure; waves are
                sine square full revstep saw half lorentz sink;
                off after boot, a wave or 'on' starts it
dacrate     DAC DMA request rate (expect ~100 kHz)
dump [a] [n]    hex dump internal flash
test [exit|reset|cal|report|ref <mV>|key <n>]
                interactive test page (buttons + probe calibration)
shot            stream the framebuffer as raw RGB565 over USB CDC
frontend [n]    analog front-end range code 0..9 (no arg = print state)
coupling [ac|dc]  input coupling: AC (default) or DC (no arg = print state)
cal [clear]     probe calibration applied to captures (no arg = print state)
update <len> <crc32>  stage and program a new app image
```

## Debugging notes / gotchas

- If `flash` returns `0x000000`, check:
  1. `CRM_APB2EN` IOMUX clock enabled;
  2. `IOMUX[0x28]` bits 24:25 = 3;
  3. W25Q reset sequence 0xAB/0x66/0x99.
- `uart_puts` adds `\r` before `\n`; strings that already contain `\r\n`
  produce `\r\r\n`.  Harmless, but avoid double CR in new code.
- The USB CDC TX/RX rings are in `usb_serial.c`; `usb_serial_poll()` must be
  called from the console task (it is, once per tick).  The updater drains USB
  RX directly with `usb_serial_getc()`.
- `system_reset()` / `NVIC_SystemReset()` is the official CMSIS path, but a
  soft reset after full app init did not reliably re-enumerate USB in testing.
  Prefer the updater’s jump-to-new-app path or physical OK+Power.
- The updater’s RAM programmer verifies each word after writing; on failure it
  loops.  Recover via physical IAP.
- Do not use `locktest` to drive PD13 low for IAP; the bootloader’s pull-up
  write overrides it.
- Known pre-existing quirk (confirmed on the bare-metal build too, do not
  chase it as an RTOS regression): a command typed in the first second after
  boot can arrive with junk bytes (e.g. `unknown command: ============info`).
  The vendor CDC stack reports phantom RX data while the boot banner is still
  being transmitted (`cdc_class.c` PMA buffer).  It is cosmetic:
  `tools/update.py` drains the banner and waits for `>` first, so updates are
  unaffected.
- DMA request routing differs per instance and is easy to get wrong:
  - `DMA1` channel 7 (scope) **needs** flexible mode:
    `DMA_SRC_SEL1(DMA1) |= 1<<24` and `CH7_SRC = 0x4F` (TMR4 overflow),
    programmed per capture in `dso510_scope.c`.
  - `DMA2` channel 3 (DAC1) must have flexible mode **off**: DAC1 is
    hard-wired to DMA2 C3.  Turning on `DMA_SRC_SEL1(DMA2)` bit 24 reroutes
    the channel to the mux and the DAC requests are never seen — verified by
    sweeping all 256 request ids, none of which moved the counter, while
    flex-off moved it for every trigger select.  `dacdbg` prints the live
    `sel0/sel1/c3ctrl/dtcnt` if this ever regresses.
  Both timers also need their `IDEN` overflow-DMA bit (`TMR_IDEN_OVFDEN`,
  bit 8) set, otherwise the timer never requests anything.
- `dacdbg` / `dacrate` are intentional diagnostics and live in
  `src/dso510/siggen.c` (`siggen_debug_dump()` / `siggen_rate_test()`): they
  re-arm the generator, dump the TMR6/DAC/DMA2 registers and time a one-shot
  64K transfer
  to report the request rate (expect ~100 kHz).
- RTOS symptom guide:
  - `RTOS ASSERT <file>:<line>` right after the banner: vector table slots
    11/14 are wrong, or `configASSERT` caught a bad handler installation.
  - `RTOS STACK OVERFLOW in '<task>'`: raise that task's stack in
    `src/page/dso510_rtos.h` (and/or `configTOTAL_HEAP_SIZE`).
  - `RTOS MALLOC FAILED`: increase `configTOTAL_HEAP_SIZE`.
  - Console alive but LCD never redraws: the `gui` task is blocked on the
    `ui_state_t` mutex; check for code holding `app_ui_lock()` across a
    blocking call.
  - `info` reports `heap: N free` very low: shrink stacks before adding
    features.
- `-MMD -MP` header dependencies are enabled; a header change (especially
  `FreeRTOSConfig.h`) now rebuilds everything that includes it.  This matters:
  a stale `port.o` built with a different config produces a silently broken
  image.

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
selftest       # clock, SPI flash, battery, scope
info           # uptime, DMA state (`off` after boot, `running` after
               # `siggen sine`), heap free/min ever
battery        # raw count, adc mV, pack mV, capacity %, charger
dacrate        # expect ~100 kHz request rate
tasks          # 6 tasks, stack high-water marks > 0
siggen         # generator state (sine 1000 Hz, 2900 mVpp, stopped)
siggen sine    # start it: 1 kHz sine on PA4
siggen square 1000 2900 50   # retune: 1 kHz square, 50 % duty
siggen off     # silence PA4 again (stays off until a reboot)
scope 512 100000
test               # test page: press the eight test buttons, then calibrate
test key 8         # inject OK: auto-range + measure the CAL signal
test report        # button coverage + calibration result
frontend 0         # analog front-end range code (0..9)
coupling ac        # input coupling (AC at boot; `coupling dc` = stock DC)
test exit          # back to the status page
help
```

Screenshot either page from the host (needs pyserial):

```sh
cd custom-fw
python3 tools/screenshot.py --port /dev/ttyACM0 -o page.png
```

Battery reader, including a flash-and-verify run (finds the CDC port itself,
follows re-enumeration, checks formulas/table/freshness/min-max and that
`info`/`selftest`/`tasks` agree):

```sh
cd custom-fw
python3 tools/test_battery.py --port auto
python3 tools/test_battery.py --port auto --flash build/dso510-custom.bin
```

Run the `--flash` form twice in a row when touching the ADC init: the second
flash exercises the "ADC already running from the previous image" path that
broke the calibration once.

After boot the console must print a banner ending in a line like

```text
FreeRTOS V11.1.0: N application tasks, H bytes heap free
```

(the idle task is created by `vTaskStartScheduler()`, so `tasks` later lists
one more task than this line, and `info` reports a slightly smaller free
heap).  The LCD header reads `DSO-510 RTOS`.  An in-app update must then
re-enumerate the CDC device within a few seconds - if it does not, the
`CONTROL.SPSEL` hand-over is broken.

A successful in-app update prints:

```text
update: OK, programming internal flash...
```

then USB disconnects and re-enumerates as `2e3c:5740`.

## Licensing / third-party

- `src/dso510/font5x7.c`: Adafruit-GFX classic 5×7 font, BSD.
- `third_party/freertos/`: FreeRTOS-Kernel 11.1.0, MIT.
- `third_party/at32usb/`: Artery AT32F403A/407 USB device library, BSD-3-Clause.
- CMSIS Core headers: Apache-2.0.
- See `custom-fw/THIRD_PARTY.md`.
