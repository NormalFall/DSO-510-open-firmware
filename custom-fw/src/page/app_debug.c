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
#define KEY_QUEUE_LEN   8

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
static QueueHandle_t s_key_queue;

static uint8_t s_capture_buf[APP_SCOPE_MAX_SAMPLES];   /* raw DMA target */
static int16_t s_view_buf[APP_SCOPE_MAX_SAMPLES];      /* calibrated copy */
static volatile int s_scope_rc;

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

  s_key_queue = xQueueCreate(KEY_QUEUE_LEN, sizeof(key_event_t));
  configASSERT(s_key_queue != NULL);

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

int app_key_receive(key_event_t *event)
{
  if (s_key_queue == NULL) {
    return 0;
  }
  return xQueueReceive(s_key_queue, event, 0) == pdTRUE ? 1 : 0;
}

/* ------------------------------------------------------------------ */
/* GUI task                                                           */
/* ------------------------------------------------------------------ */
static void draw_header(const ui_state_t *ui)
{
  gui_fill_rect(0, 0, 320, 24, 0x001F);
  gui_text(6, 4,
           ui->screen == APP_SCREEN_TEST ? "DSO-510 TEST" : "DSO-510 RTOS",
           0xFFFF, 0x001F, 2);
  gui_printf(212, 8, 0xC618, 0x001F, 1, "boot %lu",
             (unsigned long)s_boot_count);
  gui_text(280, 8, "USB", usb_serial_connected() ? 0x07E0 : 0x4208,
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

  gui_text(8, y, "Uptime", label, bg, 1);
  gui_printf(80, y, value, bg, 2, "%lu s",
             (unsigned long)(ui->uptime_ms / 1000u));

  gui_text(8, y + dy, "Flash", label, bg, 1);
  gui_printf(80, y + dy, value, bg, 2, "%06lX", (unsigned long)ui->flash_id);

  gui_text(8, y + 2 * dy, "Charger", label, bg, 1);
  gui_printf(80, y + 2 * dy, charging ? good : bad, bg, 2, "%s",
             charging ? "yes" : "no");

  gui_text(8, y + 3 * dy, "Key", label, bg, 1);
  gui_printf(80, y + 3 * dy, accent, bg, 2, "%s", key_name(ui->last_key));

  const int rx = 168;
  const int rv = 232;

  gui_text(rx, y, "DMA", label, bg, 1);
  gui_printf(rv, y,
             ui->dma_ok == SIGGEN_DMA_OFF ? label
             : (ui->dma_ok > 0 ? good : accent),
             bg, 2, "%s",
             ui->dma_ok > 0 ? "run"
                           : (ui->dma_ok == SIGGEN_DMA_SOFTWARE
                                  ? "sw"
                                  : (ui->dma_ok == SIGGEN_DMA_OFF ? "off"
                                                                  : "?")));

  gui_text(rx, y + dy, "Rate", label, bg, 1);
  gui_printf(rv, y + dy, value, bg, 2, "%lu kHz",
             (unsigned long)(ui->scope.rate / 1000u));

  gui_text(rx, y + 2 * dy, "Samples", label, bg, 1);
  gui_printf(rv, y + 2 * dy, value, bg, 2, "%lu",
             (unsigned long)ui->scope.count);

  gui_text(rx, y + 3 * dy, "Min/Max", label, bg, 1);
  /* Scale 1: "-1500/1681 mV" at scale 2 would run off the panel. */
  gui_printf(rv, y + 3 * dy + 4, value, bg, 1, "%d/%d %s", ui->scope.min,
             ui->scope.max, ui->scope.mv ? "mV" : "cnt");

  gui_text(8, y + 4 * dy, "Batt", label, bg, 1);
  if (batt.valid) {
    gui_printf(80, y + 4 * dy, batt.pct > 20u ? good : bad, bg, 2,
               "%lu%%", (unsigned long)batt.pct);
    gui_printf(132, y + 4 * dy + 4, value, bg, 1, "%lu.%02luV",
               (unsigned long)(batt.mv / 1000u),
               (unsigned long)((batt.mv % 1000u) / 10u));
  } else {
    gui_text(80, y + 4 * dy, "--", label, bg, 2);
  }

  gui_text(rx, y + 4 * dy, "Trig", label, bg, 1);
  gui_printf(rv, y + 4 * dy, value, bg, 2, "%lu",
             (unsigned long)ui->scope.trigger);

  gui_printf(8, 126, label, bg, 1, "Scope capture (PB0-7, TMR4)  [%s]",
             ui->scope.mv ? "mV" : "raw counts");
  int py = 140;
  int ph = 240 - py - 4;
  if (ui->scope.valid) {
    gui_plot(8, py, 304, ph, ui->scope.data, ui->scope.count, ui->scope.min,
             ui->scope.max, 0x07FF, bg);
  } else {
    gui_frame(8, py, 304, ph, 0x4208);
    gui_text(90, py + 40, "run: scope 512 100000", label, bg, 1);
  }
}

static void draw_ui(const ui_state_t *ui)
{
  gui_clear(0x0000);
  draw_header(ui);
  if (ui->screen == APP_SCREEN_TEST) {
    app_test_draw(ui);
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
  }
}

/* ------------------------------------------------------------------ */
/* Scope task                                                         */
/* ------------------------------------------------------------------ */
void app_scope_task(void *arg)
{
  (void)arg;
  scope_request_t req;

  for (;;) {
    if (xQueueReceive(s_scope_queue, &req, portMAX_DELAY) != pdTRUE) {
      continue;
    }

    /* 1. Raw capture: the DMA writes 8-bit counts straight from the ADC bus. */
    int rc = dso510_scope_capture(s_capture_buf, req.count, req.rate);
    uint32_t rate = dso510_scope_last_rate();

    if (rc == 0) {
      /* 2. Take a calibration snapshot (lock held for the struct copy only),
       *    then convert the buffer with the lock released. */
      dso510_cal_t cal;
      dso510_cal_get(&cal);
      dso510_cal_apply(&cal, s_capture_buf, s_view_buf, req.count);

      /* 3. Trigger and range on the published values: zero volts once
       *    calibrated, mid-scale counts when not. */
      int16_t level = cal.valid ? 0 : 128;
      uint32_t trigger = dso510_scope_find_trigger(s_view_buf, req.count,
                                                   level, DSO510_TRIG_RISING);
      int16_t min = s_view_buf[0];
      int16_t max = s_view_buf[0];
      for (uint32_t i = 1; i < req.count; i++) {
        if (s_view_buf[i] < min) min = s_view_buf[i];
        if (s_view_buf[i] > max) max = s_view_buf[i];
      }

      /* 4. Publish.  The ui lock is only held for the copy. */
      ui_state_t *ui = app_ui_lock();
      memcpy(ui->scope.data, s_view_buf, req.count * sizeof(int16_t));
      ui->scope.count = req.count;
      ui->scope.rate = rate;
      ui->scope.trigger = trigger;
      ui->scope.min = min;
      ui->scope.max = max;
      ui->scope.mv = cal.valid;
      ui->scope.valid = 1;
      app_ui_unlock();

      app_ui_refresh();
    }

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

void app_scope_print_csv(void)
{
  /* Single console-task caller, so a file-static snapshot is enough and
   * keeps 1 KiB off the console task stack. */
  static scope_view_t view;

  app_scope_view(&view);
  if (!view.valid) {
    uart_puts("# no capture available\r\n");
    return;
  }
  dso510_scope_print_csv(view.data, view.count, view.rate, view.mv);
}

/* ------------------------------------------------------------------ */
/* Housekeeping task: keys, long press, DAC/DMA supervision           */
/* ------------------------------------------------------------------ */
void app_house_task(void *arg)
{
  (void)arg;
  TickType_t last_wake = xTaskGetTickCount();
  TickType_t held_since = 0;
  int held_key = 0;

  for (;;) {
    vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(10));

    int key = keys_scan();
    if (key != 0) {
      ui_state_t *ui = app_ui_lock();
      ui->last_key = key;
      app_ui_unlock();

      key_event_t ev = {KEY_EVENT_PRESS, key};
      (void)xQueueSend(s_key_queue, &ev, 0);
      if (key == 1) {
        key_event_t off = {KEY_EVENT_POWER_OFF, key};
        (void)xQueueSend(s_key_queue, &off, 0);
      }
      app_ui_refresh();

      held_key = key;
      held_since = xTaskGetTickCount();
    }

    /* Holding any key except K1 for 3 s resets the MCU.  Hold OK through the
     * reset to keep the bootloader in IAP.  The console task prints and
     * performs the reset so there is only one console writer.  MODE+OK is the
     * page-toggle chord, so holding that pair must not reset the device. */
    if (held_key != 0 && key_is_down(held_key)) {
      if (held_key != 1 && !(key_is_down(KEY_MODE) && key_is_down(KEY_OK)) &&
          (xTaskGetTickCount() - held_since) >= pdMS_TO_TICKS(3000)) {
        key_event_t ev = {KEY_EVENT_LONG_PRESS, held_key};
        (void)xQueueSend(s_key_queue, &ev, 0);
        held_key = 0;
      }
    } else {
      held_key = 0;
    }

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
