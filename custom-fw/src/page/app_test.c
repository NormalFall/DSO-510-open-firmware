/*
 * Interactive hardware test screen for the DSO-510.
 *
 * Entered with the `test` console command, left with `test exit`.  Unlike the
 * status page it needs a human: it tracks which of the nine front-panel
 * buttons have been pressed, runs the probe calibration (hold OK) and the
 * generator loop test (hold RUN: the generator output is wired back into the
 * probe input and every waveform is captured and checked).  A short tap only
 * counts for button coverage - the two tests capture for several seconds, so
 * they need a deliberate hold.  The input service (src/input/) only reports
 * press/release edges and the press timestamp; the console task turns a held
 * RUN/OK/DOWN into app_test_hold(), and a tap into app_test_key().
 *
 * The loop test has a page of its own (APP_SCREEN_TEST_RUN): it goes there
 * when the run starts, shows one row per waveform plus "X/Y passed" while the
 * console task is inside the run, and OK returns to the page the test was
 * started from.  An OK hold for KEY_HOLD_MS cancels a run that is still going
 * - the run drains the input queue between cases itself (the console task is
 * blocked inside test_loop_run() and cannot), which is the one deliberate
 * exception to "the console task is the only queue consumer".
 *
 * Design rules (see AGENTS.md):
 *   - the test state lives in ui_state_t and is only touched under the ui
 *     mutex, so the GUI task can draw a snapshot while keys are handled;
 *   - all key input arrives as events from the input service through the
 *     console task: app_test_key() for coverage (PRESS) and app_test_hold()
 *     for the tests (a press that the console has seen held for
 *     KEY_HOLD_MS).  Nothing here scans a pin or drains a queue;
 *   - captures run in the console task (the same caller as `scope`), so the
 *     scope task remains the only owner of TMR4/DMA1;
 *   - `test key <n>` cannot hold a pin, so it enters through
 *     app_test_key_inject(), which acts as a completed hold;
 *   - the capture snapshot is a file static guarded by being
 *     console-task-only, and the drawing code only reads the ui snapshot
 *     handed to it.
 */

#include "FreeRTOS.h"
#include "task.h"

#include "dso510.h"
#include "gui.h"
#include "cal.h"
#include "siggen.h"
#include "input.h"
#include "dso510_rtos.h"

#include <stdio.h>

#define TEST_SAMPLES    512u
#define TEST_RATE       100000u
#define TEST_TIMEOUT_MS 2000u

/* Peak-to-peak counts that count as a real signal (the grounded noise
 * floor is ~5 counts and a calibration square is >100 at a usable range). */
#define TEST_CAL_MIN_PP 8

/* Keys 2..9 ('RUN'..'LEFT').  PWR (1) is deliberately excluded: pressing it
 * powers the device off, so it can never be part of a coverage test. */
#define TEST_KEY_FIRST 2
#define TEST_KEY_LAST  9
#define TEST_KEY_COUNT (TEST_KEY_LAST - TEST_KEY_FIRST + 1)

/* ------------------------------------------------------------------ */
/* Small helpers                                                      */
/* ------------------------------------------------------------------ */
static uint32_t popcount_keys(uint32_t mask)
{
  uint32_t n = 0;
  for (int key = TEST_KEY_FIRST; key <= TEST_KEY_LAST; key++) {
    if ((mask >> key) & 1u) {
      n++;
    }
  }
  return n;
}

/* Probe-referred gain as "<sign><int>.<dec> mV/count".  newlib-nano has no
 * %f, so the one decimal place is formatted by hand. */
static void format_gain(char *buf, size_t len, int32_t uv)
{
  int32_t a = uv < 0 ? -uv : uv;
  (void)snprintf(buf, len, "%s%ld.%01ld mV/count", uv < 0 ? "-" : "",
                 (long)(a / 1000), (long)((a % 1000) / 100));
}

/* Re-run one capture so the published view matches the new calibration
 * (units and front-end range).  Console task context; ignoring errors is
 * fine, the next capture or redraw fixes it. */
static void test_refresh_view(void)
{
  (void)app_scope_capture(TEST_SAMPLES, TEST_RATE, TEST_TIMEOUT_MS);
}

/* A DONE state whose calibration was dropped (e.g. `cal clear`, a failed
 * re-measure, a changed reference) is really back to "armed". */
static test_cal_state_t test_state_effective(const ui_state_t *ui)
{
  if (ui->test.cal_state == TEST_CAL_DONE && !ui->cal.valid) {
    return TEST_CAL_IDLE;
  }
  return ui->test.cal_state;
}

static uint32_t popcount_bits(uint32_t mask, uint32_t bits)
{
  uint32_t n = 0;
  for (uint32_t i = 0; i < bits; i++) {
    if ((mask >> i) & 1u) {
      n++;
    }
  }
  return n;
}

static uint32_t key_bit(int key)
{
  return (key >= TEST_KEY_FIRST && key <= TEST_KEY_LAST)
             ? (1u << (uint32_t)key)
             : 0u;
}

int app_test_active(void)
{
  ui_state_t *ui = app_ui_lock();
  int active = (ui->screen == APP_SCREEN_TEST) ||
               (ui->screen == APP_SCREEN_TEST_RUN);
  app_ui_unlock();
  return active;
}

/* The loop test, and whether it is still running (one lock, so the two
 * answers belong together).  Returns 1 when the progress page is shown. */
static int test_progress_busy(int *busy)
{
  ui_state_t *ui = app_ui_lock();
  int shown = ui->screen == APP_SCREEN_TEST_RUN;
  *busy = ui->test.loop.running;
  app_ui_unlock();
  return shown;
}

/* A HOLD that belongs to a press the loop-test page already consumed must not
 * start anything on the page it returned to (see the field comment in
 * dso510_rtos.h). */
static int test_ok_hold_ignored(void)
{
  ui_state_t *ui = app_ui_lock();
  int ignored = (int32_t)(ui->test.ignore_ok_hold_until - millis()) > 0;
  app_ui_unlock();
  return ignored;
}

uint32_t app_test_ref_mv(void)
{
  ui_state_t *ui = app_ui_lock();
  uint32_t mv = ui->test.ref_mv;
  app_ui_unlock();
  return mv;
}

void app_test_set_ref(uint32_t mv)
{
  if (mv < 100u) {
    mv = 100u;
  }
  if (mv > 20000u) {
    mv = 20000u;
  }
  ui_state_t *ui = app_ui_lock();
  ui->test.ref_mv = mv;
  /* Any calibration measured against the old amplitude is stale. */
  if (ui->test.cal_state == TEST_CAL_DONE) {
    ui->test.cal_state = TEST_CAL_IDLE;
  }
  app_ui_unlock();

  dso510_cal_clear();
  test_refresh_view();
  app_ui_refresh();
}

/* ------------------------------------------------------------------ */
/* Screen entry / reset                                               */
/* ------------------------------------------------------------------ */
void app_test_enter(void)
{
  input_flush();
  ui_state_t *ui = app_ui_lock();
  if (ui->test.ref_mv == 0u) {
    /* The CAL output is a 1 kHz square swinging over roughly the 3V3 rail;
     * measured amplitude is typically ~3 Vpp.  `test ref <mVpp>` overrides. */
    ui->test.ref_mv = 3000u;
  }
  ui->screen = APP_SCREEN_TEST;
  app_ui_unlock();

  uart_puts("test: test page active (MODE+OK or 'test exit' returns)\r\n");
  app_ui_refresh();
}

void app_test_exit(void)
{
  input_flush();
  ui_state_t *ui = app_ui_lock();
  ui->screen = APP_SCREEN_STATUS;
  ui->test.loop.running = 0;
  ui->test.loop.return_screen = APP_SCREEN_TEST;
  app_ui_unlock();

  uart_puts("test: back to the status page\r\n");
  app_ui_refresh();
}

/* Leave the loop-test progress page and return to the page the test was
 * started from (the test page in practice).  Called from the console task when
 * OK is pressed there, or when a hold arrives after the run already finished. */
static void test_progress_dismiss(void)
{
  input_flush();

  ui_state_t *ui = app_ui_lock();
  uint8_t back = ui->test.loop.return_screen;
  if (back != APP_SCREEN_TEST && back != APP_SCREEN_STATUS) {
    back = APP_SCREEN_TEST;
  }
  ui->screen = back;
  ui->test.loop.running = 0;
  ui->test.loop.return_screen = APP_SCREEN_TEST;
  /* The OK press that closed this page is still down: two seconds later the
   * console's hold policy fires its KEY_HOLD_MS gesture, and on the test page
   * that gesture means "run the probe calibration".  Swallow that one. */
  ui->test.ignore_ok_hold_until = millis() + KEY_HOLD_MS + 500u;
  app_ui_unlock();

  uart_printf("test: loop test page closed, back on the %s page\r\n",
              back == APP_SCREEN_TEST ? "test" : "status");
  app_ui_refresh();
}

void app_test_reset(void)
{
  input_flush();
  ui_state_t *ui = app_ui_lock();
  ui->test.pressed_mask = 0u;
  ui->test.press_count = 0u;
  ui->test.last_key = 0;
  ui->test.cal_state = TEST_CAL_IDLE;
  ui->test.cal_error = 0;
  ui->test.swept = 0;
  ui->test.cal_ms = millis();
  ui->test.loop.done_mask = 0u;
  ui->test.loop.pass_mask = 0u;
  ui->test.loop.running = 0;
  ui->test.loop.error = 0;
  ui->test.loop.pp = 0u;
  ui->test.loop.cancelled = 0;
  ui->test.loop.return_screen = APP_SCREEN_TEST;
  ui->test.trig.ran = 0;
  ui->test.trig.pass = 0;
  ui->test.trig.error = 0;
  ui->test.trig.why = 0; /* TRIG_OK, defined with the trigger test */
  ui->test.ignore_ok_hold_until = 0u;
  /* The cleared results belong on the test page, not on the run page. */
  ui->screen = APP_SCREEN_TEST;
  app_ui_unlock();

  dso510_cal_clear();
  test_refresh_view();
  uart_puts("test: results cleared, calibration dropped, wizard re-armed\r\n");
  app_ui_refresh();
}

void app_test_start_cal(void)
{
  ui_state_t *ui = app_ui_lock();
  if (ui->test.ref_mv == 0u) {
    ui->test.ref_mv = 3000u;
  }
  ui->test.cal_state = TEST_CAL_IDLE;
  ui->test.cal_error = 0;
  /* The wizard lives on the test page; the loop-test progress page is not
   * where its prompts are drawn. */
  ui->screen = APP_SCREEN_TEST;
  app_ui_unlock();

  uart_puts("test: hook the probe to the CAL output, hold OK ~2 s\r\n");
  app_ui_refresh();
}

/* ------------------------------------------------------------------ */
/* Probe calibration                                                  */
/* ------------------------------------------------------------------ */
/* One capture, analysed under the ui lock so no 1 KiB view is copied.
 *
 * The wizard always runs with the calibration cleared, so the published
 * samples are raw ADC counts here (scope view `mv` flag is 0) and the numbers
 * this returns are in counts. */
static int test_measure(int32_t *mean, int32_t *pp, int *mv)
{
  int rc = app_scope_capture(TEST_SAMPLES, TEST_RATE, TEST_TIMEOUT_MS);
  if (rc != 0) {
    return rc;
  }

  ui_state_t *ui = app_ui_lock();
  uint32_t count = ui->scope.count;
  int32_t sum = 0;
  int32_t lo = 32767;
  int32_t hi = -32768;

  /* Every sample is usable: dso510_scope_capture() starts the ADC clock
   * before arming the DMA, so the converter's wake-up codes never land in the
   * buffer. */
  for (uint32_t i = 0u; i < count; i++) {
    int32_t v = ui->scope.data[i];
    sum += v;
    if (v < lo) lo = v;
    if (v > hi) hi = v;
  }
  if (mv != NULL) {
    *mv = ui->scope.mv;
  }
  app_ui_unlock();

  if (count == 0u) {
    return -4;
  }
  *mean = sum / (int32_t)count;
  *pp = hi - lo;
  return 0;
}

/* One button press does the whole calibration: sweep the front-end range,
 * keep the most sensitive range whose peak-to-peak amplitude still leaves
 * headroom to the ADC rails, and derive the probe-referred gain from the
 * known amplitude of the CAL output. */
static void test_cal_run(void)
{
  ui_state_t *ui = app_ui_lock();
  uint32_t ref_mv = ui->test.ref_mv ? ui->test.ref_mv : 3000u;
  ui->test.cal_state = TEST_CAL_RUN;
  ui->test.cal_error = 0;
  app_ui_unlock();
  app_ui_refresh();

  /* The sweep must see raw counts, so park the current calibration (and put
   * it back if the new measurement fails). */
  dso510_cal_t previous;
  dso510_cal_get(&previous);
  dso510_cal_clear();

  /* The CAL output is AC coupled out of the factory: force it so a
   * `coupling dc` left by the console cannot skew the measured bias, and put
   * the previous choice back when the sweep is over. */
  dso510_coupling_t coupling_prev = dso510_scope_coupling();
  dso510_scope_set_coupling(DSO510_COUPLING_AC);

  int best_range = -1;
  int32_t best_pp = 0, best_mean = 0;
  int rc = 0;
  int swept = 0;
  int mv = 0;

  for (int r = 0; r < 10 && rc == 0; r++) {
    frontend_set_range(r);
    delay_ms(5); /* let the analog switch settle */
    int32_t mean = 0, pp = 0;
    rc = test_measure(&mean, &pp, &mv);
    if (rc != 0) {
      break;
    }
    swept++;
    /* 200 counts p-p leaves ~10 % headroom to the ADC rails. */
    if (pp > best_pp && pp <= 200) {
      best_pp = pp;
      best_mean = mean;
      best_range = r;
    }
  }

  if (rc == 0 && best_range < 0) {
    /* Everything clipped (or nothing there): use the least sensitive range
     * and report whatever it shows. */
    best_range = 4;
    frontend_set_range(best_range);
    delay_ms(5);
    rc = test_measure(&best_mean, &best_pp, &mv);
  }
  if (best_range >= 0) {
    frontend_set_range(best_range);
  }

  int ok = (rc == 0 && best_pp >= TEST_CAL_MIN_PP);

  if (ok) {
    dso510_cal_t fresh;
    fresh.valid = 1;
    fresh.range = best_range;
    fresh.bias = best_mean;
    fresh.pp_counts = best_pp;
    fresh.ref_mvpp = ref_mv;
    fresh.uv_per_count = (int32_t)((ref_mv * 1000u) / (uint32_t)best_pp);
    fresh.full_scale_mv = (fresh.uv_per_count * 255) / 1000;
    fresh.when_ms = millis();
    fresh.seq = 0; /* dso510_cal_set() owns the counter */
    dso510_cal_set(&fresh);
  } else if (previous.valid) {
    dso510_cal_set(&previous); /* keep what we had */
  }

  ui = app_ui_lock();
  ui->test.cal_error = rc;
  ui->test.cal_ms = millis();
  ui->test.swept = swept;
  ui->test.cal_state = ok ? TEST_CAL_DONE : TEST_CAL_FAIL;
  app_ui_unlock();

  dso510_scope_set_coupling(coupling_prev);

  if (rc != 0) {
    uart_printf("test: calibration capture failed (rc=%d)\r\n", rc);
    app_ui_refresh();
    return;
  }

  if (ok) {
    char gain[32];
    format_gain(gain, sizeof gain,
                (int32_t)((ref_mv * 1000u) / (uint32_t)best_pp));
    uart_printf("test: swept %d front-end ranges, picked range %d "
                "(%ld counts p-p, bias %ld)\r\n",
                swept, best_range, (long)best_pp, (long)best_mean);
    uart_printf("test: calibration PASS: %lu mVpp over %ld counts\r\n",
                (unsigned long)ref_mv, (long)best_pp);
    uart_printf("test: gain %s -> %ld mV full scale (applied to captures)\r\n",
                gain,
                (long)((((int32_t)((ref_mv * 1000u) / (uint32_t)best_pp)) * 255) /
                       1000));
  } else {
    uart_printf("test: calibration FAILED: only %ld counts p-p at range %d "
                "(is the probe on the CAL output?)\r\n",
                (long)best_pp, best_range);
    if (previous.valid) {
      uart_puts("test: previous calibration kept\r\n");
    }
  }
  /* Publish a fresh capture through the new calibration so the status page
   * and `scope` show the calibrated trace immediately. */
  test_refresh_view();
  app_ui_refresh();
}

/* ------------------------------------------------------------------ */
/* Generator loop test (RUN)                                          */
/* ------------------------------------------------------------------ */
/* For this test the generator output is wired back into the probe input
 * (PA4 -> probe tip, probe ground -> board ground).  Each case sets one
 * waveform, captures it through the same path as `scope` and compares its
 * shape numbers with a per-waveform window table measured on that loop (see
 * AGENTS.md).  Every check is a range, not a threshold, so a wrong waveform
 * fails on shape and not only on amplitude: the capture has to look like the
 * wave that was programmed, at the frequency it was programmed with.
 *
 * The numbers are raw ADC counts at front-end range 1 with the generator at
 * 1000 Hz / 2900 mVpp (the values the cases program themselves), measured
 * over eight runs of the whole page:
 *
 *   pp        peak-to-peak counts.  Square and sink reach the full DAC
 *             swing (142..155), the sine table peaks are quantised lower
 *             (135..138), the rectified shapes sit between (127..138).
 *   duty      share of samples above the mid level.  Programmed duty for
 *             square/sink (20 % -> reads 19 %), shape-dependent otherwise
 *             (full-wave = 66 %, half-wave = 32 %, Lorentz = 22 %).
 *   cross     mid-level crossings of 512 samples at 100 kHz = 5.12 periods.
 *             One per half period: 10 for sine, 20 for the full wave.  The
 *             crossings are detected with a Schmitt band around the mid
 *             level (see loop_measure()), otherwise the front-end noise turns
 *             the sawtooth's slow edge into 12..14 extra crossings.
 *   period    samples between upward crossings, i.e. the generator frequency
 *             as seen by the ADC: 100 samples = 1 kHz, 50 for the full wave's
 *             two humps.  This is the only check that looks at timing rather
 *             than shape, and it is what makes a retuned generator fail.
 *   flat/low/high/levels  shape: share of steps within +-2 counts, share of
 *             samples in the bottom and top quarter, number of occupied
 *             level bins (> 6 %).  `levels` counts the four plateaus of the
 *             reverse staircase and the two rails of square/sink; half-wave
 *             and Lorentz are both bottom-heavy, so they are told apart by
 *             their top-quarter share (~22 % for the broad sine arc of the
 *             half-wave, ~12 % for the narrow Lorentz peak - stable even
 *             when the AC-coupled baseline drifts).
 *   ramp      sawtooth only: rising steps must outnumber falling ones by 5:1
 *             (measures ~440 vs ~30 steps; every other waveform is
 *             symmetric and fails that ratio).
 *
 * Each window is the measured spread widened by about three counts or three
 * points.  `mode` (share of the most occupied level bin) is measured and
 * printed but not checked: for the half-wave and the Lorentz wave it moves by
 * ~15 points with the previous case's charge on the coupling capacitor.
 *
 * Everything is integer maths on raw ADC counts; nothing here touches the
 * GPIOs or the timers directly (captures go through app_scope_capture() so
 * the scope task stays the only owner of TMR4/DMA1). */

/* Inclusive window.  lo > hi means "not checked" (see loop_in()). */
typedef struct {
  int16_t lo, hi;
} loop_range_t;

#define RANGE(lo, hi) \
  { (int16_t)(lo), (int16_t)(hi) }
#define NOT_CHECKED   \
  { (int16_t)1, (int16_t)0 }

typedef struct {
  const char *name;
  siggen_wave_t wave;
  uint32_t duty; /* duty programmed for this case */
  /* windows, in the order documented above */
  loop_range_t pp;
  loop_range_t duty_pct;
  loop_range_t cross;
  loop_range_t period;
  loop_range_t flat_pct;
  loop_range_t low_pct;
  loop_range_t high_pct;
  loop_range_t levels;
  int16_t rise_over_fall; /* 0 = not checked, else rise >= n*(fall+1) */
} loop_case_t;

#define LOOP_SKIP      4u   /* drop the first samples after the DMA arms */
#define LOOP_SETTLE_MS 120u /* waveform switch + AC coupling settle */

/* Windows: measured min..max widened by roughly 3 counts / 3 percent, so a
 * working unit passes with margin while a wrong waveform, a wrong frequency
 * or a missing probe fails.  Order: pp, duty, cross, period, flat, low, high,
 * levels, rise_over_fall.
 *
 * The `flat` windows for square/revstep/saw/sink were widened after they turned
 * up as false FAILs on the bench unit: over ~20 back-to-back runs the share of
 * flat steps drifts with the AC-coupled baseline (square 85..92, sink 87..94,
 * revstep 83..89, saw 80..83), so their lower bounds now sit 4..6 points below
 * the observed minimum instead of on it.  The checks that identify the
 * waveform (duty, levels, ramp ratio, top/bottom share) are untouched. */
static const loop_case_t s_loop_cases[] = {
    {"sine", SIGGEN_SINE, 50,
     RANGE(130, 144), RANGE(48, 52), RANGE(9, 11), RANGE(97, 103),
     RANGE(33, 50), RANGE(28, 35), RANGE(29, 36), RANGE(7, 8), 0},
    {"square", SIGGEN_SQUARE, 20,
     RANGE(138, 160), RANGE(16, 22), RANGE(9, 11), RANGE(97, 103),
     RANGE(81, 95), RANGE(76, 84), RANGE(15, 22), RANGE(2, 2), 0},
    {"full", SIGGEN_FULL, 50,
     RANGE(130, 144), RANGE(63, 69), RANGE(19, 22), RANGE(47, 52),
     RANGE(13, 26), RANGE(10, 18), RANGE(41, 50), RANGE(6, 8), 0},
    {"revstep", SIGGEN_REV_STEP, 50,
     RANGE(135, 154), RANGE(46, 52), RANGE(9, 11), RANGE(97, 103),
     RANGE(79, 95), RANGE(22, 30), RANGE(20, 28), RANGE(3, 6), 0},
    {"saw", SIGGEN_SAWTOOTH, 50,
     RANGE(132, 152), RANGE(48, 57), RANGE(9, 11), RANGE(96, 104),
     RANGE(76, 93), RANGE(14, 26), RANGE(22, 32), RANGE(6, 8), 5},
    {"half", SIGGEN_HALF, 50,
     RANGE(130, 145), RANGE(29, 35), RANGE(9, 11), RANGE(97, 103),
     RANGE(52, 65), RANGE(52, 63), RANGE(17, 27), RANGE(2, 4), 0},
    {"lorentz", SIGGEN_LORENTZ, 50,
     RANGE(122, 136), RANGE(19, 25), RANGE(9, 11), RANGE(96, 104),
     RANGE(52, 65), RANGE(56, 68), RANGE(9, 16), RANGE(3, 5), 0},
    {"sink", SIGGEN_SINK_PULSE, 20,
     RANGE(137, 161), RANGE(16, 22), RANGE(9, 11), RANGE(97, 103),
     RANGE(83, 97), RANGE(76, 84), RANGE(15, 22), RANGE(2, 2), 0},
};

_Static_assert(sizeof(s_loop_cases) / sizeof(s_loop_cases[0]) == TEST_LOOP_COUNT,
               "TEST_LOOP_COUNT must match s_loop_cases");

/* Check ids returned by loop_verdict(); stored in test_loop_t.why so
 * `test report` can name the check that failed. */
enum {
  LOOP_OK = 0,
  LOOP_BAD_PP,
  LOOP_BAD_DUTY,
  LOOP_BAD_CROSS,
  LOOP_BAD_PERIOD,
  LOOP_BAD_FLAT,
  LOOP_BAD_LOW,
  LOOP_BAD_HIGH,
  LOOP_BAD_LEVELS,
  LOOP_BAD_RAMP,
  LOOP_CHECK_COUNT
};

static const char *const s_loop_check_names[LOOP_CHECK_COUNT] = {
    "pass",   "amplitude", "duty",   "crossings", "period",
    "flat",   "low",       "high",   "levels",    "ramp"};

typedef struct {
  int32_t pp;     /* peak-to-peak counts */
  int32_t duty;   /* percent of samples above the mid level */
  int32_t cross;  /* mid-level crossings */
  int32_t up;     /* upward mid-level crossings */
  int32_t period; /* samples between upward crossings, 0 = not measurable */
  int32_t rise;   /* rising steps */
  int32_t fall;   /* falling steps */
  int32_t flat;   /* percent of steps within +-2 counts */
  int32_t low;    /* percent of samples in the lowest quarter */
  int32_t high;   /* percent of samples in the top quarter */
  int32_t mode;   /* percent of samples in the most occupied level bin */
  int32_t levels; /* occupied level bins (> 6 %) */
} loop_stats_t;

/* One capture, analysed under the ui lock (no 2 KiB copy).  The caller keeps
 * the probe calibration cleared so the samples are raw counts. */
static int loop_measure(loop_stats_t *st)
{
  int rc = app_scope_capture(TEST_SAMPLES, TEST_RATE, TEST_TIMEOUT_MS);
  if (rc != 0) {
    return rc;
  }

  ui_state_t *ui = app_ui_lock();
  uint32_t count = ui->scope.count;
  if (count <= LOOP_SKIP + 32u) {
    app_ui_unlock();
    return -4;
  }

  int32_t lo = 32767, hi = -32768;
  for (uint32_t i = LOOP_SKIP; i < count; i++) {
    int32_t v = ui->scope.data[i];
    if (v < lo) lo = v;
    if (v > hi) hi = v;
  }
  int32_t rng = hi - lo;
  if (rng < 1) {
    rng = 1;
  }
  int32_t mid = lo + rng / 2;

  /* Schmitt band around the mid level: a crossing counts only once the
   * sample has left the band, so the ~2-count front-end noise cannot turn one
   * slow edge into a burst of crossings (the sawtooth ramp moves ~1.4 counts
   * per sample and used to read 12..14 crossings and a period of 66..100). */
  int32_t hyst = rng / 32;
  if (hyst < 2) {
    hyst = 2;
  }
  int32_t up_level = mid + hyst;
  int32_t down_level = mid - hyst;

  uint32_t n = count - LOOP_SKIP;
  uint32_t duty = 0, low = 0, high = 0, cross = 0, rise = 0, fall = 0, flat = 0;
  uint32_t up = 0;
  int32_t first_up = -1, last_up = -1;
  uint32_t bins[8] = {0};
  int32_t prev = ui->scope.data[LOOP_SKIP];
  int above = prev > mid;

  for (uint32_t i = LOOP_SKIP; i < count; i++) {
    int32_t v = ui->scope.data[i];
    if (v > mid) duty++;
    if (v < lo + rng / 4) low++;
    if (v > hi - rng / 4) high++;
    uint32_t b = (uint32_t)(((v - lo) * 8) / rng);
    bins[b > 7u ? 7u : b]++;
    if (i > LOOP_SKIP) {
      if (!above && v >= up_level) {
        /* Upward crossing: one per period (two for the full wave).  The
         * first-to-last distance divided by the number of gaps is the
         * generator period in samples. */
        above = 1;
        cross++;
        up++;
        if (first_up < 0) {
          first_up = (int32_t)i;
        }
        last_up = (int32_t)i;
      } else if (above && v <= down_level) {
        above = 0;
        cross++;
      }
      if (v > prev) rise++;
      else if (v < prev) fall++;
      if (v - prev <= 2 && prev - v <= 2) flat++;
    }
    prev = v;
  }
  app_ui_unlock();

  st->pp = rng;
  st->duty = (int32_t)(duty * 100u / n);
  st->low = (int32_t)(low * 100u / n);
  st->high = (int32_t)(high * 100u / n);
  st->cross = (int32_t)cross;
  st->up = (int32_t)up;
  st->period = (up >= 2u && last_up > first_up)
                   ? (last_up - first_up) / (int32_t)(up - 1u)
                   : 0;
  st->rise = (int32_t)rise;
  st->fall = (int32_t)fall;
  st->flat = (int32_t)(flat * 100u / (n - 1u));

  int32_t mode = 0, levels = 0;
  for (int b = 0; b < 8; b++) {
    int32_t pct = (int32_t)(bins[b] * 100u / n);
    if (pct > mode) mode = pct;
    if (pct > 6) levels++;
  }
  st->mode = mode;
  st->levels = levels;
  return 0;
}

/* Inclusive range check; an empty window (lo > hi) is not checked. */
static int loop_in(loop_range_t w, int32_t v)
{
  if (w.lo > w.hi) {
    return 1;
  }
  return v >= w.lo && v <= w.hi;
}

/* Does one capture look like the waveform we programmed, at the frequency we
 * programmed?  Returns LOOP_OK or the id of the first check that failed. */
static int loop_verdict(const loop_case_t *c, const loop_stats_t *st)
{
  if (!loop_in(c->pp, st->pp)) {
    return LOOP_BAD_PP;
  }
  if (!loop_in(c->duty_pct, st->duty)) {
    return LOOP_BAD_DUTY;
  }
  if (!loop_in(c->cross, st->cross)) {
    return LOOP_BAD_CROSS;
  }
  if (!loop_in(c->period, st->period)) {
    return LOOP_BAD_PERIOD;
  }
  if (!loop_in(c->flat_pct, st->flat)) {
    return LOOP_BAD_FLAT;
  }
  if (!loop_in(c->low_pct, st->low)) {
    return LOOP_BAD_LOW;
  }
  if (!loop_in(c->high_pct, st->high)) {
    return LOOP_BAD_HIGH;
  }
  if (!loop_in(c->levels, st->levels)) {
    return LOOP_BAD_LEVELS;
  }
  if (c->rise_over_fall > 0 &&
      st->rise < (int32_t)c->rise_over_fall * (st->fall + 1)) {
    return LOOP_BAD_RAMP;
  }
  return LOOP_OK;
}

static const char *loop_check_name(int id)
{
  if (id < 0 || id >= (int)LOOP_CHECK_COUNT) {
    return "?";
  }
  return s_loop_check_names[id];
}

/* When does OK cancel a run?
 *
 * A press is enough.  The input service reports the press edge and by the time
 * the run has started the key is already down again, so the press *is* the
 * gesture the footer offers; a cancel returns to the page the test was started
 * from.  A healthy run is over in about a second (eight cases of
 * LOOP_SETTLE_MS plus one capture each), i.e. shorter than KEY_HOLD_MS, so a
 * hold could only ever land after the last case - but a slow run is honoured
 * too (see test_loop_cancel_requested()).  No pin is read for this: both
 * signals come from the input service. */

/* Drain the input queue while the run owns the console task.
 *
 * The console is inside test_loop_run() for the whole run, so nobody else can
 * look at the queue: without this the 16 slots would fill with whatever the
 * user presses during the test and the cancel could never be seen.  This is
 * the one deliberate exception to "the console task is the only consumer".
 * PRESS events still go through app_test_key() so the button-coverage test
 * keeps counting; everything else (releases, the chord) is dropped on purpose
 * (switching pages or resetting in the middle of a capture would pull
 * TMR4/DMA1 out from under the scope task).  Returns 1 when OK asks to cancel
 * the run. */
static int test_loop_cancel_requested(void)
{
  input_event_t ev;
  int cancel = 0;

  while (input_receive(&ev)) {
    if (ev.kind == INPUT_EVENT_PRESS) {
      (void)app_test_key(ev.key);
      if (ev.key == KEY_OK) {
        cancel = 1;
      }
    }
  }

  /* The console's hold policy does not run while the run owns the console, so
   * a held OK is evaluated here: the same KEY_HOLD_MS threshold, for a run
   * that is slower than the gesture. */
  if (!cancel && input_held_ms(KEY_OK) >= KEY_HOLD_MS) {
    cancel = 1;
  }

  return cancel;
}

static void test_loop_run(void)
{
  ui_state_t *ui = app_ui_lock();
  /* The run gets its own page; remember where it was started so OK can put
   * the UI back. */
  if (ui->screen != APP_SCREEN_TEST_RUN) {
    ui->test.loop.return_screen = ui->screen;
  }
  ui->screen = APP_SCREEN_TEST_RUN;
  ui->test.loop.running = 1;
  ui->test.loop.cancelled = 0;
  ui->test.loop.done_mask = 0u;
  ui->test.loop.pass_mask = 0u;
  ui->test.loop.error = 0;
  ui->test.loop.pp = 0u;
  ui->test.loop.last = 0u;
  app_ui_unlock();

  /* Stale edges (the RUN hold that started the run, earlier taps) must not
   * count as a cancel. */
  input_flush();
  app_ui_refresh();

  uart_puts("test: loop test, generator output wired into the probe input\r\n");
  uart_puts("test: OK cancels the run\r\n");

  /* The windows are in raw counts: park the probe calibration (restored
   * below), and remember the front end and generator so the page is left
   * as we found it. */
  dso510_cal_t cal_prev;
  dso510_cal_get(&cal_prev);
  dso510_cal_clear();

  int range_prev = frontend_range();
  dso510_coupling_t coupling_prev = dso510_scope_coupling();
  siggen_state_t gen_prev;
  siggen_snapshot(&gen_prev);

  frontend_set_range(1); /* most sensitive range that still has headroom */
  dso510_scope_set_coupling(DSO510_COUPLING_AC); /* windows assume AC */
  delay_ms(20u);

  uint32_t pass_mask = 0u;
  uint32_t done_mask = 0u;
  int rc = 0;
  int cancelled = 0;

  for (uint32_t i = 0; i < TEST_LOOP_COUNT && rc == 0; i++) {
    const loop_case_t *c = &s_loop_cases[i];

    if (test_loop_cancel_requested()) {
      cancelled = 1;
      break;
    }

    siggen_set_wave(c->wave);
    siggen_set_frequency(1000u);
    siggen_set_amplitude(2900u);
    siggen_set_duty(c->duty);
    siggen_start();
    delay_ms(LOOP_SETTLE_MS);

    /* Once more after the settle: a hold that started during the waveform
     * switch should not cost a capture. */
    if (test_loop_cancel_requested()) {
      cancelled = 1;
      break;
    }

    loop_stats_t st;
    st.pp = 0;
    st.duty = 0;
    st.cross = 0;
    st.up = 0;
    st.period = 0;
    st.rise = 0;
    st.fall = 0;
    st.flat = 0;
    st.low = 0;
    st.high = 0;
    st.mode = 0;
    st.levels = 0;
    rc = loop_measure(&st);
    int why = (rc == 0) ? loop_verdict(c, &st) : LOOP_CHECK_COUNT;
    int pass = (why == LOOP_OK);
    if (pass) {
      pass_mask |= (1u << i);
    }

    ui = app_ui_lock();
    done_mask |= (1u << i);
    ui->test.loop.done_mask = done_mask;
    ui->test.loop.pass_mask = pass_mask;
    ui->test.loop.pp = (uint32_t)(st.pp < 0 ? 0 : st.pp);
    ui->test.loop.error = rc;
    ui->test.loop.last = i;
    ui->test.loop.why[i] = (uint8_t)(pass ? LOOP_OK : why);
    app_ui_unlock();
    app_ui_refresh();

    if (rc != 0) {
      uart_printf("test: %-8s capture failed (rc=%d)\r\n", c->name, rc);
    } else {
      uart_printf("test: %-8s %s  pp=%ld duty=%ld%% cross=%ld up=%ld "
                  "period=%ld flat=%ld%% low=%ld%% high=%ld%% mode=%ld%% "
                  "levels=%ld rise=%ld fall=%ld",
                  c->name, pass ? "PASS" : "FAIL", (long)st.pp,
                  (long)st.duty, (long)st.cross, (long)st.up, (long)st.period,
                  (long)st.flat, (long)st.low, (long)st.high, (long)st.mode,
                  (long)st.levels, (long)st.rise, (long)st.fall);
      if (!pass) {
        uart_printf(" -> %s out of window", loop_check_name(why));
      }
      uart_puts("\r\n");
    }
  }

  /* Back to how the page was found. */
  frontend_set_range(range_prev);
  dso510_scope_set_coupling(coupling_prev);
  siggen_set_wave(gen_prev.wave);
  siggen_set_frequency(gen_prev.hz);
  siggen_set_amplitude(gen_prev.mv);
  siggen_set_duty(gen_prev.duty);
  if (gen_prev.running) {
    siggen_start();
  } else {
    siggen_stop();
  }
  if (cal_prev.valid) {
    dso510_cal_set(&cal_prev);
  }

  ui = app_ui_lock();
  ui->test.loop.running = 0;
  ui->test.loop.cancelled = (uint8_t)(cancelled ? 1 : 0);
  ui->test.loop.seq++;
  app_ui_unlock();

  if (cancelled) {
    uart_printf("test: loop test cancelled, %lu/%u waveforms measured\r\n",
                (unsigned long)popcount_bits(done_mask, TEST_LOOP_COUNT),
                (unsigned)TEST_LOOP_COUNT);
  } else if (rc != 0) {
    uart_printf("test: loop test aborted: capture rc=%d\r\n", rc);
  } else if (pass_mask == (1u << TEST_LOOP_COUNT) - 1u) {
    uart_puts("test: loop test PASS (all 8 waveforms)\r\n");
  } else {
    uart_printf("test: loop test FAIL, %lu/8 waveforms passed\r\n",
                (unsigned long)popcount_bits(pass_mask, TEST_LOOP_COUNT));
  }

  test_refresh_view();

  if (cancelled) {
    /* A cancel is an abort, so do not park the user on a page they did not
     * ask for: go straight back to the page the test was started from.  The
     * partial verdicts stay in ui->test.loop for `test report`, and dismissing
     * also arms the OK-hold guard for the key that is probably still down. */
    test_progress_dismiss();
  } else {
    app_ui_refresh();
  }
}

/* ------------------------------------------------------------------ */
/* Trigger test (DOWN): the DAC is the trigger source                 */
/* ------------------------------------------------------------------ */
/* The generator drives the probe input with a square wave whose edges are
 * known (1 kHz, 20 % high, so one period is 100 samples at the 100 kHz
 * capture rate and the high time is ~20 of them).  The capture is analysed
 * with the same `dso510_scope_find_trigger()` the scope task uses, and the
 * trigger has to come back with the edge where the DAC put it:
 *
 *   - a rising crossing is found at all, and once more exactly one period later;
 *   - the falling crossing that follows the first rise is one high time later;
 *   - a level above the top / below the bottom of the waveform finds nothing,
 *     i.e. the level is really used and not just "first sample".
 *
 * The mid level is recomputed from the capture (the front end is AC coupled, so
 * the DAC's 0 V sits at the bias, not at a fixed count), which is also what the
 * scope task ends up with once the probe is calibrated (0 mV).
 *
 * Windows are samples at 100 kHz; they are wide enough for the edge
 * quantisation and the AC-coupled baseline drift, and `period` is the only
 * timing check - it is what makes a retuned generator fail.
 *
 * The trigger *index* itself is deliberately not checked for repeatability:
 * like the stock firmware, our capture is free-running (TMR4 -> DMA1 C7 over a
 * fixed 512-sample window), so the record starts wherever the arming lands and
 * the crossing sits at a different sample in every capture.  Making the record
 * start on the trigger is the TMR12/EXINT0 work described in
 * docs/notes/trigger.md, not a property of the detector. */
#define TEST_TRIG_DUTY 20u  /* percent high, so rise->fall is ~period/5 */

enum {
  TRIG_OK = 0,
  TRIG_BAD_CAPTURE,
  TRIG_BAD_RISE,
  TRIG_BAD_FALL,
  TRIG_BAD_PERIOD,
  TRIG_BAD_HIGH,
  TRIG_BAD_LEVEL,
  TRIG_WHY_COUNT
};

static const char *const s_trig_why[TRIG_WHY_COUNT] = {
    "pass",   "capture", "no rising edge", "no falling edge",
    "period", "high time", "level"};

static const char *trig_why_name(int id)
{
  if (id < 0 || id >= (int)TRIG_WHY_COUNT) {
    return "?";
  }
  return s_trig_why[id];
}

/* Next crossing of `level` strictly after `from`, -1 if there is none. */
static int32_t trig_next_edge(const int16_t *buf, uint32_t count, int32_t from,
                              int32_t level, int rising)
{
  for (uint32_t i = (uint32_t)(from + 1); i < count && i > 0u; i++) {
    if (rising) {
      if (buf[i - 1u] < level && buf[i] >= level) {
        return (int32_t)i;
      }
    } else {
      if (buf[i - 1u] > level && buf[i] <= level) {
        return (int32_t)i;
      }
    }
  }
  return -1;
}

/* One capture analysed with the scope's trigger detector.  Returns an
 * app_scope_capture() error or 0; `why` is TRIG_OK when every window held. */
typedef struct {
  int32_t rise;
  int32_t fall;
  int32_t period;
  int32_t high;
  int32_t level;
  int32_t pp;
  int why;
} trig_stats_t;

static int trig_measure(trig_stats_t *st)
{
  st->rise = 0;
  st->fall = 0;
  st->period = 0;
  st->high = 0;
  st->level = 0;
  st->pp = 0;
  st->why = TRIG_OK;

  int rc = app_scope_capture(TEST_SAMPLES, TEST_RATE, TEST_TIMEOUT_MS);
  if (rc != 0) {
    st->why = TRIG_BAD_CAPTURE;
    return rc;
  }

  /* Analyse under the ui lock, like loop_measure(): no 1 KiB copy. */
  ui_state_t *u = app_ui_lock();
  const scope_view_t *v = &u->scope;
  if (!v->valid || v->count < 8u) {
    st->why = TRIG_BAD_CAPTURE;
    app_ui_unlock();
    return 0;
  }

  int16_t lo = v->data[0];
  int16_t hi = v->data[0];
  for (uint32_t i = 1u; i < v->count; i++) {
    if (v->data[i] < lo) lo = v->data[i];
    if (v->data[i] > hi) hi = v->data[i];
  }
  st->pp = (int32_t)hi - (int32_t)lo;
  /* Mid of the capture: the front end is AC coupled, so the DAC's 0 V sits at
   * the bias and the level has to be derived from the waveform. */
  st->level = ((int32_t)hi + (int32_t)lo) / 2;

  st->rise = (int32_t)dso510_scope_find_trigger(v->data, v->count,
                                               (int16_t)st->level,
                                               DSO510_TRIG_RISING);
  if (st->rise == 0) {
    st->why = TRIG_BAD_RISE;
    app_ui_unlock();
    return 0;
  }

  st->fall = trig_next_edge(v->data, v->count, st->rise, st->level, 0);
  int32_t rise2 = trig_next_edge(v->data, v->count, st->rise, st->level, 1);
  if (st->fall < 0) {
    st->why = TRIG_BAD_FALL;
    app_ui_unlock();
    return 0;
  }

  st->high = st->fall - st->rise;
  st->period = (rise2 < 0) ? 0 : (rise2 - st->rise);

  if (st->period < 95 || st->period > 105) {
    st->why = TRIG_BAD_PERIOD; /* 1 kHz at 100 kHz = 100 samples */
  } else if (st->high < 10 || st->high > 30) {
    st->why = TRIG_BAD_HIGH; /* 20 % of the period */
  } else {
    /* The level has to matter: nothing above the top, nothing below the
     * bottom.  Without this a detector that ignores `level` would still pass
     * every check above. */
    int32_t ghost = (int32_t)dso510_scope_find_trigger(
        v->data, v->count, (int16_t)(hi + 8), DSO510_TRIG_RISING);
    ghost += (int32_t)dso510_scope_find_trigger(
        v->data, v->count, (int16_t)(lo - 8), DSO510_TRIG_FALLING);
    if (ghost != 0) {
      st->why = TRIG_BAD_LEVEL;
    }
  }

  app_ui_unlock();
  return 0;
}

void app_test_trigger_run(void)
{
  ui_state_t *ui = app_ui_lock();
  ui->test.trig.ran = 0;
  ui->test.trig.pass = 0;
  ui->test.trig.error = 0;
  ui->test.trig.why = TRIG_OK;
  app_ui_unlock();
  app_ui_refresh();

  uart_puts("test: trigger test, generator output wired into the probe "
            "input\r\n");

  /* Raw counts for the checks: park the calibration (restored below) and
   * remember the front end and generator so the page is left as we found it. */
  dso510_cal_t cal_prev;
  dso510_cal_get(&cal_prev);
  dso510_cal_clear();

  int range_prev = frontend_range();
  dso510_coupling_t coupling_prev = dso510_scope_coupling();
  siggen_state_t gen_prev;
  siggen_snapshot(&gen_prev);

  frontend_set_range(1);
  dso510_scope_set_coupling(DSO510_COUPLING_AC); /* mid-level is AC based */
  siggen_set_wave(SIGGEN_SQUARE);
  siggen_set_frequency(1000u);
  siggen_set_amplitude(2900u);
  siggen_set_duty(TEST_TRIG_DUTY);
  siggen_start();
  delay_ms(LOOP_SETTLE_MS);

  trig_stats_t a;
  int rc = trig_measure(&a);
  int why = a.why;

  /* Back to how the page was found. */
  frontend_set_range(range_prev);
  dso510_scope_set_coupling(coupling_prev);
  siggen_set_wave(gen_prev.wave);
  siggen_set_frequency(gen_prev.hz);
  siggen_set_amplitude(gen_prev.mv);
  siggen_set_duty(gen_prev.duty);
  if (gen_prev.running) {
    siggen_start();
  } else {
    siggen_stop();
  }
  if (cal_prev.valid) {
    dso510_cal_set(&cal_prev);
  }

  const int pass = (rc == 0 && why == TRIG_OK);

  ui = app_ui_lock();
  ui->test.trig.ran = 1;
  ui->test.trig.pass = pass;
  ui->test.trig.error = rc;
  ui->test.trig.rise = (uint32_t)(a.rise < 0 ? 0 : a.rise);
  ui->test.trig.fall = (uint32_t)(a.fall < 0 ? 0 : a.fall);
  ui->test.trig.period = (uint32_t)(a.period < 0 ? 0 : a.period);
  ui->test.trig.high = (uint32_t)(a.high < 0 ? 0 : a.high);
  ui->test.trig.level = a.level;
  ui->test.trig.pp = (a.pp < 0 ? 0 : a.pp);
  ui->test.trig.why = (uint8_t)why;
  app_ui_unlock();

  if (rc != 0) {
    uart_printf("test: trigger capture failed (rc=%d)\r\n", rc);
  } else {
    uart_printf("test: trigger square 1 kHz 20%%: rise=%ld fall=%ld "
                "period=%ld high=%ld level=%ld swing=%ld %s",
                (long)a.rise, (long)a.fall, (long)a.period, (long)a.high,
                (long)a.level, (long)a.pp, pass ? "PASS" : "FAIL");
    if (!pass) {
      uart_printf(" -> %s out of window", trig_why_name(why));
    }
    uart_puts("\r\n");
  }

  test_refresh_view();
  app_ui_refresh();
}

/* ------------------------------------------------------------------ */
/* Key handling (called by the console task from the event queue)     */
/* ------------------------------------------------------------------ */
/* What a completed HOLD of `key` would do: 1 = probe calibration, 2 = loop
 * test, 0 = nothing (a test is already running).  Reads the page state under
 * the ui mutex; called from the console task only. */
static int test_key_action(int key)
{
  int action = 0;

  ui_state_t *ui = app_ui_lock();
  if (key == KEY_RUN) {
    /* RUN wires the generator to the probe input and checks every waveform. */
    if (ui->test.cal_state != TEST_CAL_RUN && !ui->test.loop.running) {
      action = 2;
    }
  } else if (key == KEY_DOWN) {
    /* DOWN feeds the DAC square wave through the trigger detector. */
    if (ui->test.cal_state != TEST_CAL_RUN && !ui->test.loop.running) {
      action = 3;
    }
  } else if (key == KEY_OK) {
    switch (ui->test.cal_state) {
    case TEST_CAL_IDLE:
    case TEST_CAL_DONE:
    case TEST_CAL_FAIL:
      action = 1;
      break;
    default:
      break; /* a sweep is running, ignore */
    }
  }
  app_ui_unlock();

  return action;
}

static void test_key_execute(int action)
{
  if (action == 1) {
    test_cal_run();
  } else if (action == 2) {
    test_loop_run();
  } else if (action == 3) {
    app_test_trigger_run();
  }
}

/* PRESS event: button coverage, plus the "OK = leave" gesture of the loop-test
 * progress page.  The tests themselves run from app_test_hold(), which the
 * console calls once a press reaches KEY_HOLD_MS, so a tap never starts a
 * capture sweep and the console is not blocked while the key is down. */
int app_test_key(int key)
{
  if (!app_test_active()) {
    return 0;
  }

  int busy = 0;
  if (test_progress_busy(&busy) && key == KEY_OK && !busy) {
    test_progress_dismiss();
    return 1;
  }

  uint32_t bit = key_bit(key);
  if (bit == 0u) {
    return 0; /* PWR and long-press codes are not button coverage */
  }

  ui_state_t *ui = app_ui_lock();
  ui->test.pressed_mask |= bit;
  ui->test.press_count++;
  ui->test.last_key = key;
  app_ui_unlock();

  app_ui_refresh();
  return 1;
}

/* Hold: the console saw RUN, OK or DOWN stay down for KEY_HOLD_MS without the
 * press being part of a MODE+OK chord.  Run the test that button guards.
 * Called from the console task (it is the only capture caller), so the test's
 * own console output stays ordered.
 *
 * On the loop-test progress page this only ever runs when the console is
 * *not* inside the run (a run owns the console for its whole duration, so a
 * mid-run cancel has to come from test_loop_cancel_requested() inside
 * test_loop_run()).  Here a hold therefore arrives after the run and simply
 * closes the page, exactly like a tap on OK, so a long press there can never
 * fall through to the probe calibration on the test page. */
int app_test_hold(int key)
{
  if (!app_test_active()) {
    return 0;
  }

  if (key == KEY_OK && test_ok_hold_ignored()) {
    return 0;
  }

  int busy = 0;
  if (test_progress_busy(&busy)) {
    if (key == KEY_OK && !busy) {
      test_progress_dismiss();
      return 1;
    }
    return 0;
  }

  int action = test_key_action(key);
  if (action == 0) {
    return 0;
  }

  uart_printf("\r\nHOLD %s -> %s\r\n> ", key_name(key),
              action == 1 ? "probe calibration"
                          : action == 2 ? "loop test" : "trigger test");
  test_key_execute(action);
  return 1;
}

/* Console injection (`test key <n>`): there is no physical pin to hold, so the
 * injected press acts like a completed hold and starts the test immediately.
 * On the progress page it is only a press: OK closes the page, nothing else is
 * armed there. */
int app_test_key_inject(int key)
{
  if (!app_test_active()) {
    return 0;
  }

  uint32_t bit = key_bit(key);
  if (bit == 0u) {
    return 0;
  }

  ui_state_t *ui = app_ui_lock();
  int progress = ui->screen == APP_SCREEN_TEST_RUN;
  int busy = ui->test.loop.running;
  ui->test.pressed_mask |= bit;
  ui->test.press_count++;
  ui->test.last_key = key;
  app_ui_unlock();

  app_ui_refresh();
  if (progress) {
    /* On the progress page an injected key is only a press: OK closes the
     * page once the run is over, nothing else is armed there. */
    if (key == KEY_OK && !busy) {
      test_progress_dismiss();
    }
    return 1;
  }
  test_key_execute(test_key_action(key));
  return 1;
}

/* ------------------------------------------------------------------ */
/* Console report                                                     */
/* ------------------------------------------------------------------ */
void app_test_report(void)
{
  ui_state_t *ui = app_ui_lock();
  uint32_t seen = ui->test.pressed_mask & TEST_KEY_MASK;
  uint32_t presses = ui->test.press_count;
  int last = ui->test.last_key;
  test_cal_state_t cal = test_state_effective(ui);
  int cal_err = ui->test.cal_error;
  uint32_t ref_mv = ui->test.ref_mv ? ui->test.ref_mv : 3000u;
  int swept = ui->test.swept;
  /* The results live in the board-level calibration; the ui snapshot carries
   * a mirror that the gui task refreshes. */
  dso510_cal_t c = ui->cal;
  int active = ui->screen == APP_SCREEN_TEST;
  uint8_t screen = ui->screen;
  /* Loop-test results are shared page state: copy them under the lock, like
   * everything else above (they are read after the unlock no longer). */
  uint32_t loop_done = ui->test.loop.done_mask;
  uint32_t loop_pass = ui->test.loop.pass_mask;
  int loop_running = ui->test.loop.running;
  int loop_cancelled = ui->test.loop.cancelled;
  uint32_t loop_pp = ui->test.loop.pp;
  uint8_t loop_why[TEST_LOOP_COUNT];
  for (uint32_t i = 0; i < TEST_LOOP_COUNT; i++) {
    loop_why[i] = ui->test.loop.why[i];
  }
  test_trigger_t trig = ui->test.trig;
  app_ui_unlock();

  uart_printf("test page : %s\r\n", active ? "active" : "not active");
  uart_printf("screen    : %s\r\n",
              screen == APP_SCREEN_STATUS ? "status"
              : screen == APP_SCREEN_TEST ? "test"
                                          : "loop test (progress)");
  uart_printf("buttons   : %lu/%u pressed (%lu events), last %s\r\n",
              (unsigned long)popcount_keys(seen), (unsigned)TEST_KEY_COUNT,
              (unsigned long)presses, key_name(last));
  if (seen != TEST_KEY_MASK) {
    uart_printf("missing   :");
    for (int k = TEST_KEY_FIRST; k <= TEST_KEY_LAST; k++) {
      if ((seen & key_bit(k)) == 0u) {
        uart_printf(" %s", key_name(k));
      }
    }
    uart_puts("\r\n");
  } else {
    uart_puts("buttons   : PASS (all eight test buttons seen)\r\n");
  }

  if (loop_running) {
    uart_puts("loop test : running on its own page (OK cancels)\r\n");
  } else if (loop_done == 0u) {
    uart_puts("loop test : not run - wire PA4 to the probe, hold RUN ~2 s\r\n");
  } else {
    uart_printf("loop test : %lu/%u waveforms PASS%s (last %lu counts p-p)\r\n",
                (unsigned long)popcount_bits(loop_pass, TEST_LOOP_COUNT),
                (unsigned)TEST_LOOP_COUNT, loop_cancelled ? ", cancelled" : "",
                (unsigned long)loop_pp);
    for (uint32_t i = 0; i < TEST_LOOP_COUNT; i++) {
      if ((loop_done & (1u << i)) == 0u) {
        continue;
      }
      if (loop_pass & (1u << i)) {
        uart_printf("            %-8s PASS\r\n", s_loop_cases[i].name);
      } else {
        uart_printf("            %-8s FAIL (%s out of window)\r\n",
                    s_loop_cases[i].name, loop_check_name(loop_why[i]));
      }
    }
  }

  if (!trig.ran) {
    uart_puts("trigger   : not run - wire PA4 to the probe, hold DOWN ~2 s\r\n");
  } else if (trig.error != 0) {
    uart_printf("trigger   : FAIL, capture rc=%d\r\n", trig.error);
  } else {
    uart_printf("trigger   : %s  rise=%lu fall=%lu period=%lu high=%lu "
                "level=%ld swing=%ld\r\n",
                trig.pass ? "PASS" : "FAIL", (unsigned long)trig.rise,
                (unsigned long)trig.fall, (unsigned long)trig.period,
                (unsigned long)trig.high, (long)trig.level, (long)trig.pp);
    if (!trig.pass) {
      uart_printf("            (%s out of window)\r\n",
                  trig_why_name(trig.why));
    }
    uart_puts("            (DAC square 1 kHz 20 %, rising edge at `rise`)\r\n");
  }

  switch (cal) {
  case TEST_CAL_IDLE:
    uart_printf("probe cal : idle, hook the probe to CAL (%lu mVpp) and "
                "hold OK ~2 s\r\n", (unsigned long)ref_mv);
    break;
  case TEST_CAL_RUN:
    uart_puts("probe cal : auto-ranging and measuring the CAL signal\r\n");
    break;
  case TEST_CAL_DONE: {
    char gain[32];
    format_gain(gain, sizeof gain, c.uv_per_count);
    uart_printf("probe cal : PASS range %d (of %d swept), %lu mVpp over "
                "%ld counts, bias %ld\r\n",
                c.range, swept, (unsigned long)c.ref_mvpp, (long)c.pp_counts,
                (long)c.bias);
    uart_printf("gain      : %s, %ld mV full scale\r\n", gain,
                (long)c.full_scale_mv);
    uart_printf("applied   : %s (captures are %s)\r\n",
                dso510_cal_valid() ? "yes" : "no",
                dso510_cal_valid() ? "mV" : "raw counts");
    break;
  }
  case TEST_CAL_FAIL:
    if (cal_err != 0) {
      uart_printf("probe cal : FAIL, capture rc=%d - hold OK ~2 s to "
                  "retry\r\n",
                  cal_err);
    } else {
      uart_printf("probe cal : FAIL, %ld counts p-p at range %d - hold OK "
                  "~2 s to retry\r\n",
                  (long)c.pp_counts, c.range);
    }
    break;
  default:
    uart_puts("probe cal : ?\r\n");
    break;
  }
}

/* ------------------------------------------------------------------ */
/* Test page drawing (gui task only)                                  */
/* ------------------------------------------------------------------ */
static uint16_t cal_color(test_cal_state_t state, uint16_t label,
                          uint16_t good, uint16_t bad, uint16_t accent)
{
  switch (state) {
  case TEST_CAL_DONE:
    return good;
  case TEST_CAL_FAIL:
    return bad;
  case TEST_CAL_RUN:
    return accent;
  default:
    return label;
  }
}

static const char *cal_state_text(test_cal_state_t state)
{
  switch (state) {
  case TEST_CAL_IDLE:
    return "ready";
  case TEST_CAL_RUN:
    return "measuring";
  case TEST_CAL_DONE:
    return "PASS";
  case TEST_CAL_FAIL:
    return "FAIL";
  default:
    return "?";
  }
}

void app_test_draw(const ui_state_t *ui)
{
  const uint16_t bg = 0x0000;
  const uint16_t label = 0x8410;
  const uint16_t value = 0xFFFF;
  const uint16_t accent = 0xFFE0;
  const uint16_t good = 0x07E0;
  const uint16_t bad = 0xF800;
  const uint16_t dim = 0x4208;

  const test_state_t *t = &ui->test;
  uint32_t seen = t->pressed_mask & TEST_KEY_MASK;

  /* ---------------- buttons ---------------- */
  gui_text(8, 28, "Buttons", label, bg, 1);
  gui_printf(56, 28, seen == TEST_KEY_MASK ? good : value, bg, 1, "%lu/%u",
             (unsigned long)popcount_keys(seen), (unsigned)TEST_KEY_COUNT);
  if (seen == TEST_KEY_MASK) {
    gui_text(104, 28, "PASS - all eight seen", good, bg, 1);
  } else {
    gui_printf(104, 28, label, bg, 1, "press each button once (%lu events)",
               (unsigned long)t->press_count);
  }

  /* 4x2 grid: RUN UP DOWN MODE / AUTO RIGHT OK LEFT.  PWR is not tested. */
  for (int key = TEST_KEY_FIRST; key <= TEST_KEY_LAST; key++) {
    int slot = key - TEST_KEY_FIRST;
    int x = 8 + (slot % 4) * 78;
    int y = 40 + (slot / 4) * 22;
    int hit = (seen & key_bit(key)) != 0u;
    int down = key_is_down(key);

    gui_round_rect(x, y, 76, 19, 5, down ? accent : (hit ? good : dim),
                   down ? 0x0320 : bg);
    gui_text(x + 6, y + 6, key_name(key), hit ? good : label, bg, 1);
    gui_text(x + 57, y + 6, hit ? "ok" : "--", hit ? good : dim, bg, 1);
  }

  /* ---------------- probe calibration ---------------- */
  gui_text(8, 92, "Probe calibration", label, bg, 1);
  test_cal_state_t state = test_state_effective(ui);
  gui_printf(120, 92, cal_color(state, label, good, bad, accent), bg, 1, "%s",
             cal_state_text(state));

  switch (state) {
  case TEST_CAL_IDLE:
    gui_text(8, 106, "Hook the probe to the CAL output.", value, bg, 1);
    gui_text(8, 118, "Hold OK ~2 s to measure.", value, bg, 1);
    gui_printf(8, 130, label, bg, 1,
               "CAL signal: %lu mVpp  (test ref <mVpp> to change)",
               (unsigned long)t->ref_mv);
    break;
  case TEST_CAL_RUN:
    gui_text(8, 106, "Auto-ranging, measuring the CAL signal...", accent, bg,
             1);
    gui_text(8, 118, "Keep the probe on the CAL output.", label, bg, 1);
    gui_text(8, 130, "", label, bg, 1);
    break;
  case TEST_CAL_DONE: {
    char gain[32];
    format_gain(gain, sizeof gain, ui->cal.uv_per_count);
    gui_printf(8, 106, value, bg, 1, "range %d: %ld counts p-p at %lu mVpp",
               ui->cal.range, (long)ui->cal.pp_counts,
               (unsigned long)ui->cal.ref_mvpp);
    gui_printf(8, 118, good, bg, 1, "%s, %ld mV full scale", gain,
               (long)ui->cal.full_scale_mv);
    gui_printf(8, 130, label, bg, 1, "bias raw %ld   OK = measure again",
               (long)ui->cal.bias);
    break;
  }
  case TEST_CAL_FAIL:
  default:
    if (t->cal_error != 0) {
      gui_printf(8, 106, bad, bg, 1, "Calibration failed: capture rc=%d",
                 t->cal_error);
    } else {
      gui_printf(8, 106, bad, bg, 1, "Only %ld counts p-p at range %d",
                 (long)ui->cal.pp_counts, ui->cal.range);
    }
    gui_text(8, 118, "Is the probe tip on the CAL output / hook?", value, bg,
             1);
    gui_text(8, 130, "Hold OK ~2 s to retry.", accent, bg, 1);
    break;
  }

  /* ---------------- generator loop test ---------------- */
  /* One summary line only: the per-waveform checklist lives on the loop-test
   * progress page (and in `test report`), it does not belong on this page. */
  const uint32_t loop_done = t->loop.done_mask;
  const uint32_t loop_pass = t->loop.pass_mask;
  const uint32_t loop_ok = popcount_bits(loop_pass, TEST_LOOP_COUNT);

  gui_text(8, 146, "Loop test", label, bg, 1);
  if (t->loop.running) {
    gui_text(68, 146, "running...", accent, bg, 1);
  } else if (loop_done == 0u) {
    gui_text(68, 146, "wire PA4, hold RUN ~2 s", label, bg, 1);
  } else if (t->loop.cancelled) {
    gui_printf(68, 146, bad, bg, 1, "cancelled %lu/%u",
               (unsigned long)loop_ok, (unsigned)TEST_LOOP_COUNT);
  } else if (loop_ok == TEST_LOOP_COUNT) {
    gui_printf(68, 146, good, bg, 1, "PASS %lu/%u",
               (unsigned long)loop_ok, (unsigned)TEST_LOOP_COUNT);
  } else {
    gui_printf(68, 146, bad, bg, 1, "FAIL %lu/%u",
               (unsigned long)loop_ok, (unsigned)TEST_LOOP_COUNT);
  }
  if (loop_done != 0u) {
    gui_printf(250, 146, label, bg, 1, "%lu p-p", (unsigned long)t->loop.pp);
  }
  gui_text(8, 158, "per-waveform details: test report", dim, bg, 1);

  /* ---------------- trigger test (DOWN) ---------------- */
  /* The space under the loop-test summary: the DAC drives the probe and the
   * capture goes through the scope's trigger detector. */
  gui_text(8, 172, "Trigger test", label, bg, 1);
  if (t->trig.error != 0) {
    gui_printf(86, 172, bad, bg, 1, "FAIL (capture rc=%d)", t->trig.error);
  } else if (!t->trig.ran) {
    gui_text(86, 172, "hold DOWN ~2 s (DAC -> probe)", dim, bg, 1);
  } else if (t->trig.pass) {
    gui_text(86, 172, "PASS", good, bg, 1);
  } else {
    gui_printf(86, 172, bad, bg, 1, "FAIL (%s)", trig_why_name(t->trig.why));
  }

  if (t->trig.ran) {
    gui_printf(8, 184, value, bg, 1,
               "rise %lu  fall %lu  period %lu  high %lu", 
               (unsigned long)t->trig.rise, (unsigned long)t->trig.fall,
               (unsigned long)t->trig.period, (unsigned long)t->trig.high);
    gui_printf(8, 196, label, bg, 1, "level %ld counts, swing %ld p-p",
               (long)t->trig.level, (long)t->trig.pp);
  } else {
    gui_text(8, 184, "DAC square 1 kHz: the trigger must find the rising",
             dim, bg, 1);
    gui_text(8, 196, "edge, one period later the next one, then the fall.",
             dim, bg, 1);
  }

  /* ---------------- footer ---------------- */
  gui_round_rect(2, 209, 316, 30, 8, 0x0339, 0x001F);
  gui_text(10, 214, "hold 2s: RUN=loop DOWN=trig OK=cal", value, 0x001F, 1);
  gui_text(10, 225, "MODE+OK or 'test exit' = leave", 0xC618, 0x001F, 1);
  gui_printf(236, 214, accent, 0x001F, 1, "%lu frames",
             (unsigned long)ui->frames);
  gui_printf(236, 225, value, 0x001F, 1, "%lu presses",
             (unsigned long)t->press_count);
}

/* ------------------------------------------------------------------ */
/* Loop-test progress page (gui task only)                            */
/* ------------------------------------------------------------------ */
/* Shown from the moment the run starts until OK closes it, which is the whole
 * point: the console task is inside test_loop_run() while the eight captures
 * happen, so the test page cannot show progress - this page is refreshed after
 * every case by the run itself.  It keeps the count that matters afterwards
 * ("X/8 passed") and the per-waveform verdicts, and it names the failing check
 * so a broken case is identifiable without the console.  The header (title,
 * boot counter, USB) is drawn by the gui task before this. */
void app_test_draw_run(const ui_state_t *ui)
{
  const uint16_t bg = 0x0000;
  const uint16_t label = 0x8410;
  const uint16_t value = 0xFFFF;
  const uint16_t accent = 0xFFE0;
  const uint16_t good = 0x07E0;
  const uint16_t bad = 0xF800;
  const uint16_t dim = 0x4208;

  const test_loop_t *loop = &ui->test.loop;
  const uint32_t done = loop->done_mask;
  const uint32_t pass = loop->pass_mask;
  const uint32_t ok = popcount_bits(pass, TEST_LOOP_COUNT);
  const uint32_t measured = popcount_bits(done, TEST_LOOP_COUNT);
  const int running = loop->running;
  const uint32_t current = measured;

  /* ---------------- title and the pass count ---------------- */
  gui_text(8, 28, "Loop test", label, bg, 1);
  gui_printf(80, 28, (!running && ok == TEST_LOOP_COUNT) ? good : value, bg, 1,
             "%lu/%u passed", (unsigned long)ok, (unsigned)TEST_LOOP_COUNT);
  if (measured != 0u) {
    gui_printf(232, 28, label, bg, 1, "last %lu p-p", (unsigned long)loop->pp);
  }

  /* ---------------- state line ---------------- */
  if (running && current < TEST_LOOP_COUNT) {
    gui_printf(8, 42, accent, bg, 1, "running %s (%lu/%u)...",
               s_loop_cases[current].name, (unsigned long)(current + 1u),
               (unsigned)TEST_LOOP_COUNT);
  } else if (running) {
    gui_text(8, 42, "finishing...", accent, bg, 1);
  } else if (loop->cancelled) {
    gui_printf(8, 42, bad, bg, 1, "cancelled after %lu/%u",
               (unsigned long)measured, (unsigned)TEST_LOOP_COUNT);
  } else if (loop->error != 0) {
    gui_printf(8, 42, bad, bg, 1, "capture failed (rc=%d)", loop->error);
  } else if (ok == TEST_LOOP_COUNT) {
    gui_text(8, 42, "all waveforms PASS", good, bg, 1);
  } else {
    gui_printf(8, 42, bad, bg, 1, "%lu waveform(s) out of window",
               (unsigned long)(measured - ok));
  }

  gui_text(8, 56, "generator PA4 -> probe input, 1 kHz, 2900 mVpp", dim, bg, 1);

  /* ---------------- one row per waveform ---------------- */
  for (uint32_t i = 0; i < TEST_LOOP_COUNT; i++) {
    const int y = 72 + (int)i * 15;
    const int is_done = (done & (1u << i)) != 0u;
    const int is_pass = (pass & (1u << i)) != 0u;
    const int is_now = running && !is_done && (i == current);
    const uint16_t fg =
        is_done ? (is_pass ? good : bad) : (is_now ? accent : dim);

    gui_text(20, y, s_loop_cases[i].name, fg, bg, 1);
    gui_text(108, y, is_done ? (is_pass ? "ok" : "no")
                             : (is_now ? "..." : "--"),
             fg, bg, 1);
    if (is_done && !is_pass) {
      gui_text(140, y, loop_check_name(loop->why[i]), bad, bg, 1);
    }
  }

  /* ---------------- footer ---------------- */
  gui_round_rect(2, 209, 316, 30, 8, 0x0339, 0x001F);
  if (running) {
    gui_text(10, 214, "OK = cancel the run", accent, 0x001F, 1);
    gui_text(10, 225, "the generator/probe are restored afterwards", 0xC618,
             0x001F, 1);
  } else {
    gui_text(10, 214, "OK = back to the test page", value, 0x001F, 1);
    gui_text(10, 225, "hold RUN ~2 s = run the loop test again", 0xC618, 0x001F,
             1);
  }
}
