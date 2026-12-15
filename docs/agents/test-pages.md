# Probe calibration and test pages

Back to [AGENTS.md](../../AGENTS.md).  Input side: [input](input.md).

## Probe calibration state

- Board level (`src/dso510/cal.c`), not UI state.  The `scope` task snapshots
  it with `dso510_cal_get()`, converts the raw DMA buffer with
  `dso510_cal_apply()` and only then publishes under the ui lock.
- `scope_view_t` therefore carries `int16_t` samples in mV (`mv == 1`) or raw
  counts (`mv == 0`).  The test page's numbers are a display mirror in
  `ui_state_t.cal`, refreshed by the gui task.
- The calibration is measured with the front end forced to AC, so its `bias` is
  the AC-coupled mid-scale level: after `coupling dc` the same conversion still
  applies, the millivolt zero stays the AC baseline and the DC level shows up
  as an offset - calibrated measurements are an AC-mode feature.
- The probe calibration, the loop test and the trigger test save the coupling,
  force AC and restore it, like they already do with the front-end range.

## Test pages

`src/page/app_test.c` is driven by the console task only:

- `app_test_key()` for PRESS (button coverage, plus the OK press that closes
  the loop-test page) and `app_test_hold()` for a RUN/OK/DOWN press the console
  has seen held for `KEY_HOLD_MS` (runs the calibration, the loop test or the
  trigger test).
- Captures go through `app_scope_capture()` so the `scope` task stays the only
  owner of TMR4/DMA1.  `app_test_draw()` and `app_test_draw_run()` are called
  from the `gui` task only.
- Button coverage covers keys 2..9 only (`TEST_KEY_MASK` 0x03FC).  PWR is
  excluded because pressing it powers the device off.
- A hold starts the test **while the key is still down**: `test_key_action()`
  decides at that moment (a running test is skipped) and `test_key_execute()`
  runs it.  On the test page the console ignores the long press (that page
  exercises the buttons), so the 3 s reset escape is parked there - `iap hold`,
  the other pages and PWR still work.
- `test key <n>` cannot hold a physical pin, so `app_test_key_inject()` behaves
  like a completed hold and starts the test immediately; that is what keeps
  `test key 2` scriptable.

### Sections

Four sections: button coverage, probe calibration (OK), generator **loop test**
(RUN) and **trigger test** (DOWN).  The loop test shows one summary line here
(`Loop test PASS/FAIL/cancelled N/8` + p-p); the per-waveform checklist belongs
to the loop-test page and to `test report`.

### Loop test

Drives `siggen_*` for the eight waveforms, captures each through
`app_scope_capture()` and checks integer shape statistics against the
per-waveform window table `s_loop_cases` (amplitude, duty, mid-level crossings,
upward-crossing period, flat share, bottom/top-quarter share, occupied level
bins, and a rising-step ratio for the sawtooth).

- Windows are a range per check, not a threshold; a failure names the check
  (`test_loop_t.why`, `LOOP_BAD_*`).  When retuning a window, re-measure over
  several runs and keep the margin at a few counts.
- Crossings use a Schmitt band around the mid level; without it the sawtooth's
  slow edge reads front-end noise as extra crossings.
- It parks the probe calibration for raw counts, forces front-end range 1, and
  restores the calibration, the range and the generator settings afterwards -
  keep that save/restore.  Keep the checklist in `ui_state_t.test` (page
  state), not in the siggen module.

### Loop-test page and cancel

The loop test has its own page (`APP_SCREEN_TEST_RUN`, `app_test_draw_run()`).
`test_loop_run()` switches to it before the first capture and remembers
`test_loop_t.return_screen`, because the console task is blocked inside the
run.  When it ends the page stays with the per-waveform rows and the "X/8
passed" count; an OK press returns to the remembered page
(`test_progress_dismiss()`).

- Cancelling is a clean abort: front-end range, generator settings and probe
  calibration are restored, and the run prints
  `loop test cancelled, N/8 waveforms measured`.  It **returns to the page the
  test started from**; partial verdicts survive in `ui_state_t.test.loop` for
  `test report`.
- A healthy run takes about a second, i.e. less than `KEY_HOLD_MS`, so an OK
  **press** cancels (`test_loop_cancel_requested()` takes the PRESS event it
  drains; it also checks `input_held_ms(KEY_OK)` against `KEY_HOLD_MS` for a run
  that drags, because the console's gesture loop is blocked during the run).
  Do not turn the cancel back into a hold requirement - at 2 s it can never
  complete inside a healthy run.
- Dismissing arms `test_state_t.ignore_ok_hold_until` (`KEY_HOLD_MS +
  500 ms`): the dismissing press is still down, so the hold policy would
  otherwise fire its `KEY_HOLD_MS` gesture - "run the probe calibration" - two
  seconds later.  Keep that guard when changing the page flow.

### Trigger test

`app_test_trigger_run()` (hold DOWN or `test trig`) is the DAC-as-trigger-source
check: it saves/restores the generator, the front-end range and the probe
calibration, programs a 1 kHz / 20 % square (`TEST_TRIG_DUTY`), captures once
and runs the capture through `dso510_scope_find_trigger()` plus `trig_next_edge()`
with the *mid of the capture* as level (the front end is AC coupled, so there is
no fixed 0 V count).

It checks edge, next-period, high time, and that a level above the top / below
the bottom finds nothing (`TRIG_BAD_*`, reported by `test report`).  Do **not**
add a "the trigger index is stable" check: the capture is free-running
(TMR4 -> DMA1 C7 over a fixed 512-sample window), so the crossing lands at a
different sample in every record.  The stock firmware's TMR12/EXINT0 path that
would align it is described in `docs/notes/trigger.md`.
