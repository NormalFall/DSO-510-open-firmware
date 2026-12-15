/*
 * RTOS application tasks and shared state for the DSO-510.
 *
 * See src/page/dso510_rtos.h for the task layout.  Everything that touches
 * hardware from task context lives here; the console command table stays in
 * main.c and only calls into this layer.
 */

#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"
#include "task.h"

#include "dso510.h"
#include "gui.h"
#include "battery.h"
#include "siggen.h"
#include "dso510_rtos.h"
#include "usb_serial.h"

#include <string.h>

#define GUI_NOTIFY_REFRESH (1u << 0)
#define GUI_NOTIFY_REINIT  (1u << 1)
#define GUI_NOTIFY_ALL     (GUI_NOTIFY_REFRESH | GUI_NOTIFY_REINIT)

#define SCOPE_QUEUE_LEN 1

/* Live preview on the status page: while this is enabled (and that page is
 * the visible one) the scope task captures on its own every period, so the
 * waveform and the numbers next to it keep updating without a `scope`
 * command.  The default shape is 512 samples at 100 kHz - the same as the
 * plain `scope` command - and the last explicit capture request (console or
 * test page) re-uses its count/rate for the preview. */
#define SCOPE_LIVE_DEFAULT_HZ 15u
#define SCOPE_LIVE_MIN_HZ     1u
#define SCOPE_LIVE_MAX_HZ     30u
/* Quiet time after an explicit capture request.  The console prints its CSV
 * after the capture returns; without this the preview would replace the
 * published view while the caller is still printing it. */
#define SCOPE_LIVE_PAUSE_MS   2000u

typedef struct {
  uint32_t count;
  uint32_t rate;
  TaskHandle_t requester;
} scope_request_t;

static ui_state_t s_ui;
static SemaphoreHandle_t s_ui_lock;
static TaskHandle_t s_gui_task;
static volatile int s_gui_pending;

static QueueHandle_t s_scope_queue;
/* Handle of the scope task, used to wake it when the live-preview shape or
 * rate changes (it otherwise sleeps up to one preview period). */
static TaskHandle_t s_scope_task;

/* Redraw timing (see app_gui_task). */
static uint32_t s_gui_ms_sum;
static uint32_t s_gui_ms_max;
static uint32_t s_gui_redraws;

static uint8_t s_capture_buf[APP_SCOPE_MAX_SAMPLES];   /* raw DMA target */
static int16_t s_view_buf[APP_SCOPE_MAX_SAMPLES];      /* calibrated copy */
static volatile int s_scope_rc;

/* Live preview settings (see SCOPE_LIVE_* above).  s_live_hz is read by the
 * gui task to caption the plot, so it stays a single volatile word. */
static volatile uint32_t s_live_hz = SCOPE_LIVE_DEFAULT_HZ;
static uint32_t s_live_count = 512u;
static uint32_t s_live_rate = 100000u;
static volatile uint32_t s_live_pause_until;
/* Diagnostics for `scope live`: how many preview captures ran and how the
 * last one ended (captures that fail publish nothing). */
static volatile uint32_t s_live_captures;
static volatile int s_live_rc;

/* Software trigger (see app_scope_set_trigger).  s_trig_level_set remembers
 * whether the caller chose a level; until then the level follows the unit of
 * the published view (0 mV calibrated, 128 counts raw). */
static volatile int s_trig_enabled = 1;
static volatile dso510_trigger_edge_t s_trig_edge = DSO510_TRIG_RISING;
static volatile int s_trig_level_set;
static volatile int16_t s_trig_level;

/* Survives a reset; shown as "boot N" in the GUI header. */
__attribute__((section(".noinit"))) static volatile uint32_t s_boot_magic;
__attribute__((section(".noinit"))) static volatile uint32_t s_boot_count;

/* ------------------------------------------------------------------ */
/* Shared state                                                       */
/* ------------------------------------------------------------------ */
void app_ui_init(void)
{
  s_ui_lock = xSemaphoreCreateMutex();
  configASSERT(s_ui_lock != NULL);

  s_scope_queue = xQueueCreate(SCOPE_QUEUE_LEN, sizeof(scope_request_t));
  configASSERT(s_scope_queue != NULL);

  if (s_boot_magic != 0x424F4F54u) {
    s_boot_magic = 0x424F4F54u;
    s_boot_count = 0;
  }
  s_boot_count++;
}

ui_state_t *app_ui_lock(void)
{
  (void)xSemaphoreTake(s_ui_lock, portMAX_DELAY);
  return &s_ui;
}

void app_ui_unlock(void)
{
  (void)xSemaphoreGive(s_ui_lock);
}

void app_ui_refresh(void)
{
  if (s_gui_task != NULL) {
    (void)xTaskNotify(s_gui_task, GUI_NOTIFY_REFRESH, eSetBits);
  } else {
    /* GUI task not running yet: remember to redraw on its first iteration. */
    s_gui_pending = 1;
  }
}

void app_ui_reinit_lcd(void)
{
  if (s_gui_task != NULL) {
    (void)xTaskNotify(s_gui_task, GUI_NOTIFY_REINIT, eSetBits);
  } else {
    s_gui_pending = 1;
  }
}

/* ------------------------------------------------------------------ */
/* GUI task                                                           */
/* ------------------------------------------------------------------ */
static void draw_header(const ui_state_t *ui)
{
  gui_round_rect(2, 2, 316, 22, 7, 0x0339, 0x001F);
  const char *title = ui->screen == APP_SCREEN_STATUS
                          ? "DSO-510 RTOS"
                          : (ui->screen == APP_SCREEN_USB ? "DSO-510 USB"
                                                         : "DSO-510 TEST");
  gui_text_font(10, 5, title, 0xFFFF, 0x001F, 1, &gui_font_big);
  gui_printf(236, 9, 0xC618, 0x001F, 1, "boot %lu",
             (unsigned long)s_boot_count);
  gui_text(292, 9, "USB", usb_serial_connected() ? 0x07E0 : 0x4208,
           0x001F, 1);
}

static void draw_status_page(const ui_state_t *ui)
{
  const uint16_t bg = 0x0000;
  const uint16_t label = 0x8410;
  const uint16_t value = 0xFFFF;
  const uint16_t accent = 0xFFE0;
  const uint16_t good = 0x07E0;
  const uint16_t bad = 0xF800;

  /* Battery snapshot: the gui task holds the ui lock, the battery module only
   * ever takes its own lock inside (ui -> battery, never the reverse). */
  battery_view_t batt;
  battery_snapshot(&batt);
  const int charging = battery_charging();

  const int y = 30;
  const int dy = 20;
  /* Labels sit 4 px lower so they line up with the 16 px value cells. */
  const int ly = y + 4;

  gui_text(8, ly, "Uptime", label, bg, 1);
  gui_printf_font(80, y, value, bg, 1, &gui_font_big, "%lu s",
                  (unsigned long)(ui->uptime_ms / 1000u));

  gui_text(8, ly + dy, "Flash", label, bg, 1);
  gui_printf_font(80, y + dy, value, bg, 1, &gui_font_big, "%06lX",
                  (unsigned long)ui->flash_id);

  gui_text(8, ly + 2 * dy, "Charger", label, bg, 1);
  gui_printf_font(80, y + 2 * dy, charging ? good : bad, bg, 1, &gui_font_big,
                  "%s", charging ? "yes" : "no");

  gui_text(8, ly + 3 * dy, "Key", label, bg, 1);
  gui_printf_font(80, y + 3 * dy, accent, bg, 1, &gui_font_big, "%s",
                  key_name(ui->last_key));

  const int rx = 168;
  const int rv = 232;

  gui_text(rx, ly, "DMA", label, bg, 1);
  gui_printf_font(rv, y,
                  ui->dma_ok == SIGGEN_DMA_OFF
                      ? label
                      : (ui->dma_ok > 0 ? good : accent),
                  bg, 1, &gui_font_big, "%s",
                  ui->dma_ok > 0 ? "run"
                                : (ui->dma_ok == SIGGEN_DMA_SOFTWARE
                                       ? "sw"
                                       : (ui->dma_ok == SIGGEN_DMA_OFF ? "off"
                                                                      : "?")));

  gui_text(rx, ly + dy, "Rate", label, bg, 1);
  gui_printf_font(rv, y + dy, value, bg, 1, &gui_font_big, "%lu kHz",
                  (unsigned long)(ui->scope.rate / 1000u));

  gui_text(rx, ly + 2 * dy, "Samples", label, bg, 1);
  gui_printf_font(rv, y + 2 * dy, value, bg, 1, &gui_font_big, "%lu",
                  (unsigned long)ui->scope.count);

  gui_text(rx, ly + 3 * dy, "Min/Max", label, bg, 1);
  /* 5x8: "-1500/1681 mV" is the widest value on this page. */
  gui_printf(rv, y + 3 * dy + 4, value, bg, 1, "%d/%d %s", ui->scope.min,
             ui->scope.max, ui->scope.mv ? "mV" : "cnt");

  gui_text(8, ly + 4 * dy, "Batt", label, bg, 1);
  if (batt.valid) {
    gui_printf_font(80, y + 4 * dy, batt.pct > 20u ? good : bad, bg, 1,
                    &gui_font_big, "%lu%%", (unsigned long)batt.pct);
    gui_printf(116, y + 4 * dy + 4, value, bg, 1, "%lu.%02luV",
               (unsigned long)(batt.mv / 1000u),
               (unsigned long)((batt.mv % 1000u) / 10u));
  } else {
    gui_text_font(80, y + 4 * dy, "--", label, bg, 1, &gui_font_big);
  }

  gui_text(rx, ly + 4 * dy, "Trig", label, bg, 1);
  gui_printf_font(rv, y + 4 * dy, value, bg, 1, &gui_font_big, "%lu",
                  (unsigned long)ui->scope.trigger);

  /* Fixed vertical range: the plot never rescales to the capture's min/max,
   * so an idle input is a flat line instead of a screen full of noise and the
   * trace does not jump between captures.  The span is the full 8-bit range of
   * the capture (255 counts, or `full_scale_mv` once calibrated); the millivolt
   * case is zero-centred because the calibration removes the bias. */
  const uint32_t live_hz = app_scope_live_hz();
  const int16_t span = ui->scope.span > 0 ? ui->scope.span : 255;
  const int16_t lo = ui->scope.mv ? (int16_t)(-(int32_t)span / 2) : 0;
  const int16_t hi = (int16_t)(lo + span);

  if (live_hz != 0u) {
    gui_printf(10, 128, accent, bg, 1,
               "Scope live %lu Hz (PB0-7, TMR4)  %d..%d %s",
               (unsigned long)live_hz, lo, hi, ui->scope.mv ? "mV" : "cnt");
  } else {
    gui_printf(10, 128, label, bg, 1,
               "Scope capture (PB0-7, TMR4)  %d..%d %s", lo, hi,
               ui->scope.mv ? "mV" : "cnt");
  }

  int py = 140;
  int ph = 240 - py - 5;
  if (!ui->scope.valid) {
    gui_round_rect(2, py, 316, ph, 8, 0x4208, bg);
    gui_text(88, py + 40, live_hz != 0u ? "waiting for the first capture..."
                                       : "run: scope 512 100000",
             label, bg, 1);
  } else {
    gui_plot(2, py, 316, ph, 8, 0x4208, ui->scope.data, ui->scope.count, lo,
             hi, 0x07FF, bg);
  }
}

static void draw_ui(const ui_state_t *ui)
{
  gui_clear(0x0000);
  draw_header(ui);
  if (ui->screen == APP_SCREEN_TEST) {
    app_test_draw(ui);
  } else if (ui->screen == APP_SCREEN_TEST_RUN) {
    /* The loop test draws its own progress page while it runs. */
    app_test_draw_run(ui);
  } else if (ui->screen == APP_SCREEN_USB) {
    app_usb_draw(ui);
  } else {
    draw_status_page(ui);
  }
}

void app_gui_task(void *arg)
{
  (void)arg;
  s_gui_task = xTaskGetCurrentTaskHandle();

  if (s_gui_pending) {
    s_gui_pending = 0;
    (void)xTaskNotify(s_gui_task, GUI_NOTIFY_REFRESH, eSetBits);
  }

  for (;;) {
    uint32_t flags = 0;
    (void)xTaskNotifyWait(0, GUI_NOTIFY_ALL, &flags, pdMS_TO_TICKS(1000));

    ui_state_t *ui = app_ui_lock();
    const uint32_t t_start = millis(); /* draw + flush, not the lock wait */

    ui->uptime_ms = millis();
    ui->frames++;
    /* Display mirror of the board-level calibration (ui -> cal lock order;
     * the calibration module never takes the ui lock, so this cannot
     * deadlock). */
    dso510_cal_get(&ui->cal);

    if ((flags & GUI_NOTIFY_REINIT) != 0u) {
      (void)lcd_init();
      gui_init();
    }

    draw_ui(ui);
    app_ui_unlock();

    gui_flush();

    /* Redraw cost: one page draw plus the framebuffer flush (the wait for the
     * ui lock is not counted).  The live preview asks for up to
     * SCOPE_LIVE_MAX_HZ of these, so `info` reports what one actually takes. */
    const uint32_t dt = millis() - t_start;
    s_gui_ms_sum += dt;
    s_gui_redraws++;
    if (dt > s_gui_ms_max) {
      s_gui_ms_max = dt;
    }
  }
}

uint32_t app_gui_redraw_avg_ms(void)
{
  const uint32_t n = s_gui_redraws;
  return n == 0u ? 0u : s_gui_ms_sum / n;
}

uint32_t app_gui_redraw_max_ms(void)
{
  return s_gui_ms_max;
}

/* ------------------------------------------------------------------ */
/* Scope task                                                         */
/* ------------------------------------------------------------------ */
/* One capture through the whole pipeline and publish it into the ui state.
 * Returns the raw capture return code (0 = ok). */
static int scope_capture_publish(uint32_t count, uint32_t rate)
{
  /* 1. Raw capture: the DMA writes 8-bit counts straight from the ADC bus. */
  int rc = dso510_scope_capture(s_capture_buf, count, rate);
  uint32_t actual = dso510_scope_last_rate();

  if (rc != 0) {
    return rc;
  }

  /* 2. Take a calibration snapshot (lock held for the struct copy only),
   *    then convert the buffer with the lock released. */
  dso510_cal_t cal;
  dso510_cal_get(&cal);
  dso510_cal_apply(&cal, s_capture_buf, s_view_buf, count);

  /* 3. Trigger and range on the published values: zero volts once
   *    calibrated, mid-scale counts when not. */
  int16_t level = s_trig_level_set ? s_trig_level
                                   : (int16_t)(cal.valid ? 0 : 128);
  uint32_t trigger = 0;
  if (s_trig_enabled) {
    trigger = dso510_scope_find_trigger(s_view_buf, count, level, s_trig_edge);
  }
  int16_t min = s_view_buf[0];
  int16_t max = s_view_buf[0];
  for (uint32_t i = 1; i < count; i++) {
    if (s_view_buf[i] < min) min = s_view_buf[i];
    if (s_view_buf[i] > max) max = s_view_buf[i];
  }

  /* 4. Publish.  The ui lock is only held for the copy. */
  ui_state_t *ui = app_ui_lock();
  memcpy(ui->scope.data, s_view_buf, count * sizeof(int16_t));
  ui->scope.count = count;
  ui->scope.rate = actual;
  ui->scope.trigger = trigger;
  ui->scope.min = min;
  ui->scope.max = max;
  /* Fixed plot range: the whole 8-bit span, in mV once calibrated.  The GUI
   * must not rescale to min/max - that made an idle input look like a full
   * screen of noise and made the trace jump between captures. */
  ui->scope.span = (int16_t)(cal.valid ? cal.full_scale_mv : 255);
  ui->scope.mv = cal.valid;
  ui->scope.valid = 1;
  ui->scope.seq++;
  app_ui_unlock();

  app_ui_refresh();
  return 0;
}

void app_scope_live_set(uint32_t hz)
{
  if (hz > SCOPE_LIVE_MAX_HZ) {
    hz = SCOPE_LIVE_MAX_HZ;
  }
  s_live_hz = hz;
  /* Wake a scope task that is waiting for the old period, so `scope live on`
   * and `usb on` start the stream immediately instead of after up to 1 s. */
  if (s_scope_task != NULL) {
    (void)xTaskAbortDelay(s_scope_task);
  }
  /* Redraw now, so the caption and the empty-plot hint follow at once. */
  app_ui_refresh();
}

uint32_t app_scope_live_hz(void)
{
  return s_live_hz;
}

uint32_t app_scope_live_captures(void)
{
  return s_live_captures;
}

int app_scope_live_last_rc(void)
{
  return s_live_rc;
}

/* Should the scope task capture on its own right now?  That is the case when
 * the preview is enabled, the status page is the visible one (the test pages
 * need the ADC for their own captures and draw their own data) and no
 * explicit request has just been served. */
static int scope_live_active(void)
{
  if (s_live_hz == 0u) {
    return 0;
  }
  if ((int32_t)(millis() - s_live_pause_until) < 0) {
    return 0;
  }

  ui_state_t *ui = app_ui_lock();
  int page = (ui->screen == APP_SCREEN_STATUS) ||
             (ui->screen == APP_SCREEN_USB);
  app_ui_unlock();
  /* USB mode stops the preview by setting the rate to 0 when it is paused. */
  return page;
}

void app_scope_task(void *arg)
{
  (void)arg;
  scope_request_t req;
  s_scope_task = xTaskGetCurrentTaskHandle();

  for (;;) {
    /* Wait for a capture request; when the live preview is on, wake up once
     * per period instead of blocking forever. */
    uint32_t hz = s_live_hz;
    TickType_t wait;
    req.requester = NULL;

    if (hz != 0u) {
      if (hz < SCOPE_LIVE_MIN_HZ) {
        hz = SCOPE_LIVE_MIN_HZ;
      }
      if (hz > SCOPE_LIVE_MAX_HZ) {
        hz = SCOPE_LIVE_MAX_HZ;
      }
      wait = pdMS_TO_TICKS(1000u / hz);
      if (wait == 0u) {
        wait = 1u;
      }
    } else {
      /* Sleep until a capture request arrives; app_scope_live_set() wakes the
       * task with xTaskAbortDelay() when the preview is enabled. */
      wait = portMAX_DELAY;
    }

    if (xQueueReceive(s_scope_queue, &req, wait) != pdTRUE) {
      if (!scope_live_active()) {
        continue;
      }
      /* Self-driven preview capture: nobody is waiting for it. */
      req.count = s_live_count;
      req.rate = s_live_rate;
      req.requester = NULL;
    }

    int rc = scope_capture_publish(req.count, req.rate);

    if (req.requester == NULL) {
      s_live_captures++;
      s_live_rc = rc;
      continue; /* live preview: no requester to wake up */
    }

    /* Explicit request (console, test page): adopt its shape for the live
     * preview and keep the preview away from the published view long enough
     * for the caller to print it. */
    s_live_count = req.count;
    s_live_rate = req.rate;
    s_live_pause_until = millis() + SCOPE_LIVE_PAUSE_MS;
    s_scope_rc = rc;
    (void)xTaskNotifyGive(req.requester);
  }
}

int app_scope_capture(uint32_t count, uint32_t rate, uint32_t timeout_ms)
{
  if (count < 2u) {
    count = 2u;
  }
  if (count > APP_SCOPE_MAX_SAMPLES) {
    count = APP_SCOPE_MAX_SAMPLES;
  }
  if (rate == 0u) {
    rate = 100000u;
  }

  TaskHandle_t self = xTaskGetCurrentTaskHandle();

  /* Drop a notification left over from an earlier, timed-out request. */
  (void)ulTaskNotifyTake(pdTRUE, 0);

  scope_request_t req = {count, rate, self};
  if (xQueueSend(s_scope_queue, &req, pdMS_TO_TICKS(timeout_ms)) != pdTRUE) {
    return -2;
  }
  if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(timeout_ms)) == 0u) {
    return -3;
  }
  return s_scope_rc;
}

void app_scope_view(scope_view_t *out)
{
  ui_state_t *ui = app_ui_lock();
  *out = ui->scope;
  app_ui_unlock();
}

uint32_t app_scope_seq(void)
{
  ui_state_t *ui = app_ui_lock();
  uint32_t seq = ui->scope.seq;
  app_ui_unlock();
  return seq;
}

void app_scope_set_trigger(int enabled, dso510_trigger_edge_t edge)
{
  s_trig_enabled = enabled ? 1 : 0;
  s_trig_edge = (edge == DSO510_TRIG_FALLING) ? DSO510_TRIG_FALLING
                                             : DSO510_TRIG_RISING;
  app_ui_refresh();
}

void app_scope_set_trigger_level(int16_t level)
{
  s_trig_level = level;
  s_trig_level_set = 1;
  app_ui_refresh();
}

void app_scope_trigger(int *enabled, dso510_trigger_edge_t *edge,
                       int16_t *level)
{
  if (enabled != 0) {
    *enabled = s_trig_enabled;
  }
  if (edge != 0) {
    *edge = s_trig_edge;
  }
  if (level != 0) {
    *level = s_trig_level_set ? s_trig_level
                              : (int16_t)(dso510_cal_valid() ? 0 : 128);
  }
}

void app_scope_live_config(uint32_t count, uint32_t rate)
{
  if (count < 2u) {
    count = 2u;
  }
  if (count > APP_SCOPE_MAX_SAMPLES) {
    count = APP_SCOPE_MAX_SAMPLES;
  }
  if (rate == 0u) {
    rate = 100000u;
  }
  s_live_count = count;
  s_live_rate = rate;
  if (s_scope_task != NULL) {
    (void)xTaskAbortDelay(s_scope_task);
  }
  app_ui_refresh();
}

void app_scope_live_config_get(uint32_t *count, uint32_t *rate)
{
  if (count != 0) {
    *count = s_live_count;
  }
  if (rate != 0) {
    *rate = s_live_rate;
  }
}

void app_scope_print_csv(const scope_view_t *view)
{
  /* The caller owns the snapshot (a scope_view_t is ~2 KiB, too much for the
   * console task stack): printing from its own copy also means the live
   * preview cannot replace the capture halfway through the CSV. */
  if (view == 0 || !view->valid) {
    uart_puts("# no capture available\r\n");
    return;
  }
  dso510_scope_print_csv(view->data, view->count, view->rate, view->mv);
}

/* ------------------------------------------------------------------ */
/* Housekeeping task: battery sampling                                 */
/* ------------------------------------------------------------------ */
void app_house_task(void *arg)
{
  (void)arg;
  TickType_t last_wake = xTaskGetTickCount();

  for (;;) {
    vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(10));

    /* Battery: battery_poll() keeps the 1 s cadence (like the stock power
     * monitor) and publishes the module snapshot; this task owns ADC1 and is
     * the only caller.  The GUI and the console read the snapshot. */
    (void)battery_poll(millis());
  }
}

/*
 * Signal generator supervisor.  The generator itself is board-level code
 * (src/dso510/siggen.c); it needs a task to be usable, because nothing else
 * notices that the DMA stopped moving samples - without this task a broken
 * DMA path would just freeze the output instead of falling back to software
 * stepping.
 *
 * The output is **off until something asks for it**: the `siggen`/`sine on`
 * console commands enable it, the test page's loop test enables it for the
 * duration of the run and restores the previous state afterwards.  This task
 * only supervises whatever is currently programmed.
 */
void app_siggen_task(void *arg)
{
  (void)arg;
  TickType_t last_wake = xTaskGetTickCount();
  int reported = SIGGEN_DMA_OFF - 1; /* nothing published yet */

  for (;;) {
    vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(20));

    /* siggen_poll() applies no configuration itself, prints nothing and does
     * not take the ui lock: it only verifies the DMA path, steps the DAC in
     * software fallback mode and returns the resulting state.  Publishing
     * (ui->dma_ok) and the one-shot status line stay here. */
    int dma = siggen_poll(millis());
    if (dma == reported) {
      continue;
    }
    reported = dma;

    ui_state_t *ui = app_ui_lock();
    ui->dma_ok = dma;
    app_ui_unlock();

    if (dma == SIGGEN_DMA_SOFTWARE) {
      uart_puts("\r\nDMA2 C3  : not running, falling back to software DAC "
                "updates\r\n> ");
    } else if (dma == SIGGEN_DMA_RUNNING) {
      uart_puts("\r\nDMA2 C3  : running\r\n> ");
    }
    app_ui_refresh();
  }
}

/* ------------------------------------------------------------------ */
/* Diagnostics                                                        */
/* ------------------------------------------------------------------ */
static char task_state_char(eTaskState state)
{
  switch (state) {
  case eRunning:
    return 'R';
  case eReady:
    return 'r';
  case eBlocked:
    return 'B';
  case eSuspended:
    return 'S';
  case eDeleted:
    return 'D';
  default:
    return '?';
  }
}

void app_debug_report(void)
{
  static TaskStatus_t status[8];
  uart_puts("task        state prio stack_free\r\n");

  UBaseType_t count = uxTaskGetSystemState(status, 8u, NULL);
  for (UBaseType_t i = 0; i < count; i++) {
    uart_printf("%-11s %c     %u    %lu\r\n", status[i].pcTaskName,
                task_state_char(status[i].eCurrentState),
                (unsigned)status[i].uxCurrentPriority,
                (unsigned long)status[i].usStackHighWaterMark);
  }
}
