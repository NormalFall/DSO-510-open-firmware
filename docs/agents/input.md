# Input service, gestures and page switching

Back to [AGENTS.md](../../AGENTS.md).  Test pages: [test-pages](test-pages.md).

## Input service

`src/input/input.{c,h}` (deliberately not in `src/dso510/`) is the only pin
poller that produces input events:

- Its task calls `keys_scan()` every 10 ms for debounced press edges and reads
  the raw pins (`key_is_down()`) for releases, then posts `input_event_t` items
  to one queue (`input_receive()`).
- Event kinds are **edges only**: PRESS, RELEASE, CHORD (MODE+OK went down
  together).  There is no hold/long-press event.  Each event carries `down_ms`
  (timestamp of the press it belongs to), `t_ms` (when it was produced) and
  `held_ms` (press length, 0 for PRESS); live state is readable from any task
  with `input_press_ms()` / `input_held_ms()` / `input_key_down()` /
  `input_chord_down()`.
- The module never takes the ui lock and never redraws; the console task is the
  only consumer and owns the policy (page toggle, reset, test start) and all
  console output.
- Do not scan the pins from the console, the GUI or the test page - add an
  event instead.  Raw state stays readable through `key_is_down()` (GUI,
  `keys`, `selftest`), and `input_flush()` empties the queue between tests
  (`keys flush`, `test reset`, page switches).
- **One deliberate exception:** while the generator loop test runs the console
  task is inside `test_loop_run()`, so the run drains the queue itself
  (`test_loop_cancel_requested()`, `src/page/app_test.c`) between cases to keep
  the 16 slots from filling and to see the cancel.  It forwards PRESS events to
  `app_test_key()` (button coverage) and deliberately drops everything else -
  do not add page switches or resets there.

## Hold and long press

Hold and long press are **console policy, not input events**.
`console_key_gestures()` in `src/main.c` runs on the console's 1 ms tick:

- For each key it compares `millis() - input_press_ms(key)` against
  `KEY_HOLD_MS` (2 s, `app_test_hold()`) and `KEY_LONG_MS` (3 s, reset
  escape), and
  remembers the press timestamp that already fired each gesture.  A gesture
  happens **once per press while the key is still down** and re-arms on the
  next press.
- Both thresholds are skipped while `input_chord_down()` (MODE+OK), so holding
  the chord never starts a test or resets.
- Keep new time-based gestures (hold-to-repeat scrolling, ...) in that loop and
  timestamp-keyed; do not re-add a hold event to the input module.
- A press that starts *and* ends while the console is blocked in a command
  (`scope`, a test run, the updater) never reaches that loop, so `RELEASE` runs
  `console_gesture_on_release()` and applies the same thresholds to the event's
  `held_ms` - otherwise a hold that falls inside a capture is lost and the
  button looks dead.
- A `CHORD` marks both keys' presses as handled (it owns their holds), so
  releasing a long MODE+OK cannot fall through to "run the probe calibration".

## PWR is not an event

K1/PD2 is EXINT2 (IOMUX EXINT source 3 = port D, falling edge, NVIC IRQ 8 at
priority 0).  `power_key_init()` sets it up but leaves the line disabled; the
`input` task calls `power_key_arm()` only after the pin has been seen released
for 20 ms, so the press/release bounce while powering on cannot shut the board
down again.

`EXINT2_Handler()` shuts down directly and must stay ISR-safe:
`power_off_hw()` uses raw register writes only (no `siggen_stop()` mutex, no
console output, no kernel calls), then drives PD3 low and parks the CPU.
`power_off()` (the `off` command) uses the same path.  Do not post a power-off
key event - it could be delayed by a test.

## Fake input (console debug)

`key press|release|tap <n|name>` and `key chord` call `input_inject_*()` in
`src/input/input.c`: synthetic edges go through the same queue and the same
`s_press_ms` state as the scanner, so the console, `console_key_gestures()` and
the test pages behave exactly as for a real press.  `key` alone prints the
debounced state; `keys` still prints the raw pins.  `tools/fake_keys.py` wraps
the commands for scripted sequences (`tap`, `hold`, `chord`, `--file`).

- Only the console task injects (the queue send is thread-safe, the
  `s_press_ms` one-writer rule is not).  Keep hands off the buttons meanwhile:
  a physical press of the same key takes it over (the scanner clears the fake
  flag), so `key release` will not release it.
- PWR is refused - PD2 is EXINT2, so power-off stays a hardware path.
- Injection only makes edges: a hold is `key press`, the wait, `key release`,
  not a new event kind.  `KEY_LONG_MS` still runs the reset escape, which on
  this board powers the unit off (the soft reset drops PD3), so the host tool
  warns and releases `press` keys when it exits.  Separate MODE and OK presses
  produce one CHORD, exactly like the scanner.
- `test key <n>` remains the test-page shortcut (it calls
  `app_test_key_inject()` directly and bypasses the queue); use `key ...` to
  exercise the real event path.

## Page switching

MODE+OK (keys 5+8) toggles the status and test pages.  The input task posts one
CHORD event when both are down (either press order), the console handles it and
the page switch flushes the event queue.  `app_test_active()` is true for both
test pages, so a chord on the loop-test progress page leaves to the status page
(a run cannot be interrupted that way - the console is inside it).
