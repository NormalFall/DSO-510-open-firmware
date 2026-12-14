/*
 * Interactive hardware test screen for the DSO-510.
 *
 * Entered with the `test` console command, left with `test exit`.  Unlike the
 * status page it needs a human: it walks through a probe calibration (ground
 * the probe -> press OK, apply a known DC -> press OK) and tracks which of the
 * nine front-panel buttons have been pressed since the screen was armed.
 *
 * Design rules (see AGENTS.md):
 *   - the test state lives in ui_state_t and is only touched under the ui
 *     mutex, so the GUI task can draw a snapshot while keys are handled;
 *   - keys arrive from the house task through the console task, which calls
 *     app_test_key(); nothing here scans the GPIOs;
 *   - captures run in the console task (the same caller as `scope`), so the
 *     scope task remains the only owner of TMR4/DMA1;
 *   - both tasks may call into this file, so the capture snapshot is a file
 *     static guarded by being console-task-only, and the drawing code only
 *     reads the ui snapshot handed to it.
 */

#include "FreeRTOS.h"
#include "task.h"

#include "dso510.h"
#include "gui.h"
#include "battery.h"
#include "dso510_rtos.h"
#include "usb_serial.h"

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

static uint32_t key_bit(int key)
{
  return (key >= TEST_KEY_FIRST && key <= TEST_KEY_LAST)
             ? (1u << (uint32_t)key)
             : 0u;
}

int app_test_active(void)
{
  ui_state_t *ui = app_ui_lock();
  int active = ui->screen == APP_SCREEN_TEST;
  app_ui_unlock();
  return active;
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
  ui_state_t *ui = app_ui_lock();
  ui->screen = APP_SCREEN_STATUS;
  app_ui_unlock();

  uart_puts("test: back to the status page\r\n");
  app_ui_refresh();
}

void app_test_reset(void)
{
  ui_state_t *ui = app_ui_lock();
  ui->test.pressed_mask = 0u;
  ui->test.press_count = 0u;
  ui->test.last_key = 0;
  ui->test.cal_state = TEST_CAL_IDLE;
  ui->test.cal_error = 0;
  ui->test.swept = 0;
  ui->test.cal_ms = millis();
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
  app_ui_unlock();

  uart_puts("test: hook the probe to the CAL output and press OK\r\n");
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

  /* Skip the first samples: the capture start is always a bit dirty. */
  for (uint32_t i = 3u; i < count; i++) {
    int32_t v = ui->scope.data[i];
    sum += v;
    if (v < lo) lo = v;
    if (v > hi) hi = v;
  }
  if (mv != NULL) {
    *mv = ui->scope.mv;
  }
  app_ui_unlock();

  if (count <= 4u) {
    return -4;
  }
  *mean = sum / (int32_t)(count - 3u);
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
/* Key handling (called by the console task)                          */
/* ------------------------------------------------------------------ */
int app_test_screen_chord(int key)
{
  /* MODE+OK toggles the status and test pages.  Whichever of the two is
   * pressed second is the chord, because the other one is already held -
   * so this works in both press orders and needs no debounce or queue
   * post-processing.  Checking the pin here (rather than in the house task)
   * also means the individual press events keep their normal latency. */
  if (key == KEY_OK) {
    return key_is_down(KEY_MODE);
  }
  if (key == KEY_MODE) {
    return key_is_down(KEY_OK);
  }
  return 0;
}

int app_test_key(int key)
{
  if (!app_test_active()) {
    return 0;
  }

  uint32_t bit = key_bit(key);
  if (bit == 0u) {
    return 0; /* long-press codes are not button coverage */
  }

  int action = 0; /* 1 = zero step, 2 = reference step, 3 = restart */

  ui_state_t *ui = app_ui_lock();
  ui->test.pressed_mask |= bit;
  ui->test.press_count++;
  ui->test.last_key = key;

  if (key == 8) { /* OK runs the calibration */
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

  app_ui_refresh();

  if (action == 1) {
    test_cal_run();
  }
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
  app_ui_unlock();

  uart_printf("test page : %s\r\n", active ? "active" : "not active");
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

  switch (cal) {
  case TEST_CAL_IDLE:
    uart_printf("probe cal : idle, hook the probe to CAL (%lu mVpp) and "
                "press OK\r\n", (unsigned long)ref_mv);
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
      uart_printf("probe cal : FAIL, capture rc=%d - press OK to retry\r\n",
                  cal_err);
    } else {
      uart_printf("probe cal : FAIL, %ld counts p-p at range %d - press OK "
                  "to retry\r\n",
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

  /* Battery snapshot taken under the ui lock (ui -> battery lock order). */
  battery_view_t batt;
  battery_snapshot(&batt);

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

    gui_frame(x, y, 76, 19, down ? accent : (hit ? good : dim));
    gui_fill_rect(x + 1, y + 1, 74, 17, down ? 0x0320 : bg);
    gui_text(x + 5, y + 6, key_name(key), hit ? good : label, bg, 1);
    gui_text(x + 56, y + 6, hit ? "ok" : "--", hit ? good : dim, bg, 1);
  }

  /* ---------------- probe calibration ---------------- */
  gui_text(8, 92, "Probe calibration", label, bg, 1);
  test_cal_state_t state = test_state_effective(ui);
  gui_printf(120, 92, cal_color(state, label, good, bad, accent), bg, 1, "%s",
             cal_state_text(state));

  switch (state) {
  case TEST_CAL_IDLE:
    gui_text(8, 106, "Hook the probe to the CAL output.", value, bg, 1);
    gui_text(8, 118, "Press OK: auto-range + measure.", value, bg, 1);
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
    gui_text(8, 130, "Press OK to try again.", accent, bg, 1);
    break;
  }

  /* ---------------- live state ---------------- */
  const int ly = 156;
  const int lx2 = 168;

  gui_text(8, ly, "Batt", label, bg, 1);
  if (batt.valid) {
    gui_printf(56, ly, batt.pct > 20u ? good : bad, bg, 1,
               "%lu.%02lu V %lu%%", (unsigned long)(batt.mv / 1000u),
               (unsigned long)((batt.mv % 1000u) / 10u),
               (unsigned long)batt.pct);
  } else {
    gui_text(56, ly, "--", label, bg, 1);
  }

  gui_text(8, ly + 14, "DMA", label, bg, 1);
  gui_printf(56, ly + 14, ui->dma_ok > 0 ? good : accent, bg, 1, "%s",
             ui->dma_ok > 0 ? "running" : (ui->dma_ok == 0 ? "software" : "?"));

  gui_text(8, ly + 28, "Flash", label, bg, 1);
  gui_printf(56, ly + 28, ui->flash_id != 0u ? value : dim, bg, 1, "%06lX",
             (unsigned long)ui->flash_id);

  gui_text(lx2, ly, "Chg", label, bg, 1);
  const int charging = battery_charging();
  gui_printf(lx2 + 48, ly, charging ? accent : value, bg, 1, "%s",
             charging ? "yes" : "no");

  gui_text(lx2, ly + 14, "USB", label, bg, 1);
  gui_printf(lx2 + 48, ly + 14,
             usb_serial_connected() ? good : dim, bg, 1, "%s",
             usb_serial_connected() ? "yes" : "no");

  gui_text(lx2, ly + 28, "Keys", label, bg, 1);
  gui_printf(lx2 + 48, ly + 28, value, bg, 1, "%s", key_name(t->last_key));

  gui_text(240, ly + 14, "Cal", label, bg, 1);
  gui_printf(272, ly + 14, ui->cal.valid ? good : dim, bg, 1, "%s",
             ui->cal.valid ? "on" : "off");

  /* ---------------- footer ---------------- */
  gui_fill_rect(0, 208, 320, 32, 0x001F);
  gui_text(8, 213, "OK = run the probe calibration", value, 0x001F, 1);
  gui_text(8, 224, "MODE+OK or 'test exit' = leave", 0xC618, 0x001F, 1);
  gui_printf(232, 213, accent, 0x001F, 1, "%lu frames",
             (unsigned long)ui->frames);
  gui_printf(232, 224, value, 0x001F, 1, "%lu presses",
             (unsigned long)t->press_count);
}
