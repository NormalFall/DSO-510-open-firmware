/*
 * RTOS application tasks and shared state for the DSO-510.
 *
 * See include/dso510_rtos.h for the task layout.  Everything that touches
 * hardware from task context lives here; the console command table stays in
 * main.c and only calls into this layer.
 */

#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"
#include "task.h"

#include "dso510.h"
#include "dso510_gui.h"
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

static uint8_t s_capture_buf[APP_SCOPE_MAX_SAMPLES];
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
static void draw_ui(const ui_state_t *ui)
{
  const uint16_t bg = 0x0000;
  const uint16_t label = 0x8410;
  const uint16_t value = 0xFFFF;
  const uint16_t accent = 0xFFE0;
  const uint16_t good = 0x07E0;
  const uint16_t bad = 0xF800;

  gui_clear(bg);
  gui_fill_rect(0, 0, 320, 24, 0x001F);
  gui_text(6, 4, "DSO-510 RTOS", 0xFFFF, 0x001F, 2);
  gui_printf(212, 8, 0xC618, 0x001F, 1, "boot %lu",
             (unsigned long)s_boot_count);
  gui_text(280, 8, "USB", usb_serial_connected() ? 0x07E0 : 0x4208,
           0x001F, 1);

  const int y = 30;
  const int dy = 20;

  gui_text(8, y, "Uptime", label, bg, 1);
  gui_printf(80, y, value, bg, 2, "%lu s",
             (unsigned long)(ui->uptime_ms / 1000u));

  gui_text(8, y + dy, "Flash", label, bg, 1);
  gui_printf(80, y + dy, value, bg, 2, "%06lX", (unsigned long)ui->flash_id);

  gui_text(8, y + 2 * dy, "Charger", label, bg, 1);
  gui_printf(80, y + 2 * dy, ui->charger ? good : bad, bg, 2, "%s",
             ui->charger ? "yes" : "no");

  gui_text(8, y + 3 * dy, "Key", label, bg, 1);
  gui_printf(80, y + 3 * dy, accent, bg, 2, "%s", key_name(ui->last_key));

  const int rx = 168;
  const int rv = 232;

  gui_text(rx, y, "DMA", label, bg, 1);
  gui_printf(rv, y, ui->dma_ok > 0 ? good : accent, bg, 2, "%s",
             ui->dma_ok > 0 ? "run" : (ui->dma_ok == 0 ? "sw" : "?"));

  gui_text(rx, y + dy, "Rate", label, bg, 1);
  gui_printf(rv, y + dy, value, bg, 2, "%lu kHz",
             (unsigned long)(ui->scope.rate / 1000u));

  gui_text(rx, y + 2 * dy, "Samples", label, bg, 1);
  gui_printf(rv, y + 2 * dy, value, bg, 2, "%lu",
             (unsigned long)ui->scope.count);

  gui_text(rx, y + 3 * dy, "Min/Max", label, bg, 1);
  gui_printf(rv, y + 3 * dy, value, bg, 2, "%u/%u", ui->scope.min,
             ui->scope.max);

  gui_text(8, y + 4 * dy, "Batt", label, bg, 1);
  if (ui->battery_valid) {
    gui_printf(80, y + 4 * dy, ui->battery_pct > 20u ? good : bad, bg, 2,
               "%lu%%", (unsigned long)ui->battery_pct);
    gui_printf(132, y + 4 * dy + 4, value, bg, 1, "%lu.%02luV",
               (unsigned long)(ui->battery_mv / 1000u),
               (unsigned long)((ui->battery_mv % 1000u) / 10u));
  } else {
    gui_text(80, y + 4 * dy, "--", label, bg, 2);
  }

  gui_text(rx, y + 4 * dy, "Trig", label, bg, 1);
  gui_printf(rv, y + 4 * dy, value, bg, 2, "%lu",
             (unsigned long)ui->scope.trigger);

  gui_text(8, 126, "Scope capture (PB0-7, TMR4, scope task)", label, bg, 1);
  int py = 140;
  int ph = 240 - py - 4;
  if (ui->scope.valid) {
    gui_plot(8, py, 304, ph, ui->scope.data, ui->scope.count, 0x07FF, bg);
  } else {
    gui_frame(8, py, 304, ph, 0x4208);
    gui_text(90, py + 40, "run: scope 512 100000", label, bg, 1);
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
    ui->charger = charger_present();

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

    int rc = dso510_scope_capture(s_capture_buf, req.count, req.rate);
    uint32_t rate = dso510_scope_last_rate();
    uint32_t trigger = 0u;
    uint8_t min = 0u;
    uint8_t max = 0u;

    if (rc == 0) {
      trigger = dso510_scope_find_trigger(s_capture_buf, req.count, 128u,
                                          DSO510_TRIG_RISING);
      min = 0xFFu;
      max = 0u;
      for (uint32_t i = 0; i < req.count; i++) {
        if (s_capture_buf[i] < min) min = s_capture_buf[i];
        if (s_capture_buf[i] > max) max = s_capture_buf[i];
      }

      ui_state_t *ui = app_ui_lock();
      memcpy(ui->scope.data, s_capture_buf, req.count);
      ui->scope.count = req.count;
      ui->scope.rate = rate;
      ui->scope.trigger = trigger;
      ui->scope.min = min;
      ui->scope.max = max;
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

void app_battery_view(battery_view_t *out)
{
  ui_state_t *ui = app_ui_lock();
  out->valid = ui->battery_valid;
  out->raw = ui->battery_raw;
  out->raw_min = ui->battery_raw_min;
  out->raw_max = ui->battery_raw_max;
  out->mv = ui->battery_mv;
  out->pct = ui->battery_pct;
  out->age_ms = out->valid ? millis() - ui->battery_ms : 0u;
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
  dso510_scope_print_csv(view.data, view.count, view.rate);
}

/* ------------------------------------------------------------------ */
/* Housekeeping task: keys, long press, DAC/DMA supervision           */
/* ------------------------------------------------------------------ */
void app_house_task(void *arg)
{
  (void)arg;
  TickType_t last_wake = xTaskGetTickCount();
  TickType_t held_since = 0;
  uint32_t start_ms = millis();
  uint32_t next_batt_ms = start_ms;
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
     * performs the reset so there is only one console writer. */
    if (held_key != 0 && key_is_down(held_key)) {
      if (held_key != 1 &&
          (xTaskGetTickCount() - held_since) >= pdMS_TO_TICKS(3000)) {
        key_event_t ev = {KEY_EVENT_LONG_PRESS, held_key};
        (void)xQueueSend(s_key_queue, &ev, 0);
        held_key = 0;
      }
    } else {
      held_key = 0;
    }

    /* Battery: this task owns ADC1.  Sample once per second, like the stock
     * 1 s power monitor; the GUI and the console only read the snapshot. */
    if ((int32_t)(millis() - next_batt_ms) >= 0) {
      uint16_t raw = 0;
      next_batt_ms += 1000u;

      if (battery_read(&raw) == 0) {
        ui_state_t *batt = app_ui_lock();
        if (!batt->battery_valid || raw < batt->battery_raw_min) {
          batt->battery_raw_min = raw;
        }
        if (!batt->battery_valid || raw > batt->battery_raw_max) {
          batt->battery_raw_max = raw;
        }
        batt->battery_raw = raw;
        batt->battery_mv = battery_mv(raw);
        batt->battery_pct = battery_percent(batt->battery_mv);
        batt->battery_ms = millis();
        batt->battery_valid = 1;
        app_ui_unlock();
      }
    }

    /* DAC: confirm the DMA-driven sine is running, otherwise fall back to
     * software stepping like the bare-metal build did. */
    ui_state_t *ui = app_ui_lock();
    int dma_ok = ui->dma_ok;
    app_ui_unlock();

    if (dma_ok < 0) {
      if ((millis() - start_ms) >= 100u) {
        dma_ok = dac_dma_running();
        ui = app_ui_lock();
        ui->dma_ok = dma_ok;
        app_ui_unlock();
        uart_printf("\r\nDMA2 C3  : %s\r\n> ",
                    dma_ok ? "running" : "not running");
        if (!dma_ok) {
          uart_puts("falling back to software DAC updates\r\n> ");
        }
        app_ui_refresh();
      }
    } else if (!dma_ok) {
      dac_software_step();
    }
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

void app_tasks_report(void)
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
