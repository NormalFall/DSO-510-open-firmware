/*
 * RTOS application layer for the DSO-510 custom firmware.
 *
 * The firmware is split into four tasks:
 *
 *   console  (prio 4)  USB CDC + USART1 command line, owns all console output
 *                      and the in-app updater loop
 *   scope    (prio 3)  owns TMR4/DMA1 channel 7 and the ADC sample buffer;
 *                      captures are requested over a queue
 *   house    (prio 2)  10 ms key scan + long press + DAC/DMA supervision +
 *                      1 s battery sample (owns ADC1)
 *   gui      (prio 1)  redraws the 320x240 framebuffer on notification or
 *                      once per second
 *
 * Shared state (what the GUI shows, the latest capture) lives in one
 * ui_state_t guarded by a mutex, so the GUI task can draw a consistent
 * snapshot while the other tasks keep running.
 */

#ifndef DSO510_RTOS_H
#define DSO510_RTOS_H

#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"

/* Task priorities (higher number = higher priority). */
#define APP_PRIO_CONSOLE 4
#define APP_PRIO_SCOPE   3
#define APP_PRIO_HOUSE   2
#define APP_PRIO_GUI     1

/* Stack sizes in words (4 bytes each). */
#define APP_STACK_CONSOLE 768
#define APP_STACK_SCOPE   512
#define APP_STACK_HOUSE   320
#define APP_STACK_GUI     512

#define APP_SCOPE_MAX_SAMPLES 1024

/* ------------------------------------------------------------------ */
/* Shared UI state                                                    */
/* ------------------------------------------------------------------ */
typedef struct {
  uint8_t data[APP_SCOPE_MAX_SAMPLES];
  uint32_t count;
  uint32_t rate;
  uint32_t trigger;
  uint8_t min;
  uint8_t max;
  int valid;
} scope_view_t;

typedef struct {
  uint32_t uptime_ms;
  uint32_t flash_id;
  uint32_t flash_mid;
  int last_key;
  int charger;
  int dma_ok;
  /* Battery, sampled once per second by the house task (ADC1 channel 13). */
  int battery_valid;
  uint16_t battery_raw;
  uint16_t battery_raw_min;
  uint16_t battery_raw_max;
  uint32_t battery_mv;
  uint32_t battery_pct;
  uint32_t battery_ms;
  scope_view_t scope;
} ui_state_t;

/* Snapshot of the last battery sample, as shown by the GUI and `battery`. */
typedef struct {
  int valid;
  uint16_t raw;
  uint16_t raw_min;   /* range since boot (all samples this session) */
  uint16_t raw_max;
  uint32_t mv;
  uint32_t pct;
  uint32_t age_ms;
} battery_view_t;

/* Key / housekeeping events posted to the console task. */
typedef enum {
  KEY_EVENT_PRESS = 0,
  KEY_EVENT_LONG_PRESS = 1,
  KEY_EVENT_POWER_OFF = 2,
} key_event_kind_t;

typedef struct {
  key_event_kind_t kind;
  int key;
} key_event_t;

/* ------------------------------------------------------------------ */
/* Task setup                                                         */
/* ------------------------------------------------------------------ */
void app_ui_init(void);   /* mutex + key queue, call before task creation */

void app_console_task(void *arg);
void app_scope_task(void *arg);
void app_house_task(void *arg);
void app_gui_task(void *arg);

/* ------------------------------------------------------------------ */
/* Console-facing helpers                                             */
/* ------------------------------------------------------------------ */
ui_state_t *app_ui_lock(void);
void app_ui_unlock(void);
void app_ui_refresh(void);      /* redraw "now" */
void app_ui_reinit_lcd(void);   /* lcd_init() + gui_init() + redraw */

int app_key_receive(key_event_t *event);   /* non-blocking, 1 = got one */

int app_scope_capture(uint32_t count, uint32_t rate, uint32_t timeout_ms);
void app_scope_view(scope_view_t *out);
void app_scope_print_csv(void);
void app_battery_view(battery_view_t *out);

void app_tasks_report(void);   /* `tasks` console command */

#endif /* DSO510_RTOS_H */
