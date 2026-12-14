/*
 * RTOS application layer for the DSO-510 custom firmware.
 *
 * The firmware is split into five tasks:
 *
 *   console  (prio 4)  USB CDC + USART1 command line, owns all console output
 *                      and the in-app updater loop
 *   scope    (prio 3)  owns TMR4/DMA1 channel 7 and the ADC sample buffer;
 *                      captures are requested over a queue
 *   house    (prio 2)  10 ms key scan + long press + 1 s battery sample
 *                      (owns ADC1)
 *   siggen   (prio 2)  supervises the DAC1/TMR6/DMA2 C3 signal generator
 *                      (src/dso510/siggen.c): confirms the DMA moves samples
 *                      and falls back to software stepping when it does not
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

#include "cal.h"

/* Task priorities (higher number = higher priority). */
#define APP_PRIO_CONSOLE 4
#define APP_PRIO_SCOPE   3
#define APP_PRIO_BUTTONS 2
#define APP_PRIO_HOUSE   2
#define APP_PRIO_SIGGEN  2
#define APP_PRIO_GUI     1

/* Stack sizes in words (4 bytes each). */
#define APP_STACK_CONSOLE 768
#define APP_STACK_SCOPE   512
#define APP_STACK_BUTTONS 256
#define APP_STACK_HOUSE   320
#define APP_STACK_SIGGEN  320
#define APP_STACK_GUI     512

#define APP_SCOPE_MAX_SAMPLES 1024

/* ------------------------------------------------------------------ */
/* Shared UI state                                                    */
/* ------------------------------------------------------------------ */
/* Latest capture as published by the `scope` task, already run through the
 * probe calibration: `data` holds probe-referred millivolts when `mv` is set,
 * raw ADC counts otherwise. */
typedef struct {
  int16_t data[APP_SCOPE_MAX_SAMPLES];
  uint32_t count;
  uint32_t rate;
  uint32_t trigger;
  int16_t min;
  int16_t max;
  int mv;      /* 1 = samples are mV, 0 = raw ADC counts */
  int valid;
} scope_view_t;

/* ------------------------------------------------------------------ */
/* Interactive hardware test screen                                   */
/* ------------------------------------------------------------------ */
/* The status page is the default; `test` switches to the test page and
 * `test exit` switches back.  The test page is driven by the physical keys
 * (through the house task), everything it needs lives in test_state_t so the
 * GUI can draw a snapshot under the ui lock. */
#define APP_SCREEN_STATUS 0u
#define APP_SCREEN_TEST   1u
/* Separate page for the generator loop test: it shows per-case progress while
 * the console task is busy inside the run, then "X/Y passed" and an OK prompt.
 * OK on that page returns to the page the test was started from; a 2 s OK hold
 * cancels a run that is still going.  See app_test.c. */
#define APP_SCREEN_TEST_RUN 2u

#define TEST_KEY_MASK (0x03FCu) /* bits 2..9 = RUN..LEFT (PWR excluded) */

typedef enum {
  TEST_CAL_IDLE = 0,   /* armed: waiting for OK */
  TEST_CAL_RUN,        /* sweeping the front-end range and measuring */
  TEST_CAL_DONE,       /* calibration values valid */
  TEST_CAL_FAIL,       /* capture or sanity check failed */
} test_cal_state_t;

/* Generator loop test (RUN on the test page): the generator output is wired
 * back into the probe input, one waveform is captured per case and compared
 * against the windows measured on hardware.  Results are page state, not
 * board state - the checklist mirrors them for the GUI. */
#define TEST_LOOP_COUNT 8u

typedef struct {
  uint32_t done_mask;  /* bit n: case n has a verdict */
  uint32_t pass_mask;  /* bit n: case n passed */
  int running;         /* a run is in progress */
  int error;           /* last capture error, 0 = ok */
  uint32_t pp;         /* peak-to-peak counts of the last case */
  uint32_t seq;        /* bumped when a run finishes */
  uint32_t last;       /* index of the last measured case */
  /* Per case: which check failed.  0 = pass, otherwise the check id defined
   * by app_test.c (amplitude, duty, crossings, period, ...).  Only used to
   * explain a FAIL in `test report`; the GUI shows ok/no. */
  uint8_t why[TEST_LOOP_COUNT];
  /* Progress page (APP_SCREEN_TEST_RUN) state. */
  uint8_t cancelled;     /* the run was cancelled with a 2 s OK hold */
  uint8_t return_screen; /* page to go back to when the page is dismissed */
} test_loop_t;

/* Test-page state.  The calibration *results* are not here: they live in the
 * board-level module (src/dso510/cal.h) and are applied by the capture
 * pipeline.  This struct only tracks the page's own state machine. */

/* Trigger test (DOWN on the test page).  The generator drives the probe input
 * with a known square wave and the capture is pushed through the same trigger
 * detection the scope task uses (`dso510_scope_find_trigger()`), so the DAC is
 * literally the trigger source: the detector has to find the rising edge, the
 * next one exactly one period later, the falling edge one high-time later, and
 * nothing at all when the level sits outside the waveform. */
typedef struct {
  int ran;        /* a measurement is available */
  int pass;       /* every check inside its window */
  int error;      /* last app_scope_capture() error, 0 = ok */
  uint32_t rise;  /* first rising crossing (sample index) */
  uint32_t fall;  /* falling crossing that follows it */
  uint32_t period;/* samples between the first two rising crossings */
  uint32_t high;  /* samples above the level between rise and fall */
  int32_t level;  /* trigger level used (raw counts, mid of the capture) */
  int32_t pp;     /* peak-to-peak of the capture */
  uint8_t why;    /* failing check id, defined by app_test.c */
} test_trigger_t;

typedef struct {
  uint32_t pressed_mask; /* keys pressed at least once since reset */
  uint32_t press_count;
  int last_key;

  test_cal_state_t cal_state;
  int cal_error;       /* last app_scope_capture() error, 0 = ok */
  uint32_t ref_mv;     /* peak-to-peak amplitude of the cal signal (mV) */
  int swept;           /* number of front-end ranges the last sweep tried */
  uint32_t cal_ms;     /* millis() of the last calibration step */

  test_loop_t loop;    /* generator -> probe loop test (RUN) */
  test_trigger_t trig; /* generator -> probe trigger test (DOWN) */
  /* millis() until which an OK HOLD is ignored.  Dismissing the loop-test
   * page arms this: the OK press that closed the page is still down, and the
   * buttons task would post its HOLD two seconds later - on the test page
   * that HOLD means "run the probe calibration". */
  uint32_t ignore_ok_hold_until;
} test_state_t;

typedef struct {
  uint32_t uptime_ms;
  uint32_t flash_id;
  uint32_t flash_mid;
  int last_key;
  int dma_ok;
  uint8_t screen;      /* APP_SCREEN_STATUS, APP_SCREEN_TEST or
                        * APP_SCREEN_TEST_RUN */
  uint32_t frames;     /* GUI redraws since boot (test screen counter) */
  scope_view_t scope;
  /* Snapshot of the board-level calibration, refreshed by the gui task at the
   * start of every redraw.  Display only: the authoritative state lives in
   * src/dso510_cal.c and is written with dso510_cal_set(). */
  dso510_cal_t cal;
  test_state_t test;
} ui_state_t;

/* Button events produced by the `buttons` task and consumed by the console
 * task (the only console writer).  The queue is the single input path: the
 * console never scans the pins or measures a hold itself.  PWR is not here:
 * PD2 is an EXINT2 falling edge that shuts the board down directly (see
 * power_key_init()/EXINT2_Handler()), so no event can be delayed. */
typedef enum {
  KEY_EVENT_PRESS = 0,     /* debounced press edge */
  KEY_EVENT_RELEASE = 1,   /* debounced release edge */
  KEY_EVENT_HOLD = 2,      /* held for KEY_HOLD_MS (posted once) */
  KEY_EVENT_LONG_PRESS = 3,/* held for KEY_LONG_MS (posted once) */
  KEY_EVENT_CHORD = 4,     /* MODE+OK went down together (posted once) */
} key_event_kind_t;

typedef struct {
  key_event_kind_t kind;
  int key;       /* key code for PRESS/RELEASE/HOLD/LONG_PRESS */
  uint32_t t_ms; /* millis() when the buttons task produced the event */
} key_event_t;

/* Buttons task cadence and hold thresholds.  HOLD is the deliberate hold the
 * test page uses to start a test; LONG_PRESS is the 3 s reset escape. */
#define KEY_SCAN_MS  10u
#define KEY_HOLD_MS  2000u
#define KEY_LONG_MS  3000u

/* ------------------------------------------------------------------ */
/* Task setup                                                         */
/* ------------------------------------------------------------------ */
void app_ui_init(void);   /* mutex + key queue, call before task creation */

void app_console_task(void *arg);
void app_scope_task(void *arg);
void app_buttons_task(void *arg);
void app_house_task(void *arg);
void app_siggen_task(void *arg);
void app_gui_task(void *arg);

/* ------------------------------------------------------------------ */
/* Console-facing helpers                                             */
/* ------------------------------------------------------------------ */
ui_state_t *app_ui_lock(void);
void app_ui_unlock(void);
void app_ui_refresh(void);      /* redraw "now" */
void app_ui_reinit_lcd(void);   /* lcd_init() + gui_init() + redraw */

int app_key_receive(key_event_t *event);   /* non-blocking, 1 = got one */
void app_key_flush(void);                  /* drop all queued button events */

int app_scope_capture(uint32_t count, uint32_t rate, uint32_t timeout_ms);
void app_scope_view(scope_view_t *out);
void app_scope_print_csv(void);

/* Interactive test screen (`test` console command). */
void app_test_enter(void);              /* show the test page */
void app_test_exit(void);               /* back to the status page */
int app_test_active(void);              /* 1 on the test/loop-test pages */
int app_test_key(int key);              /* press: coverage + OK leaves the
                                         * loop-test page when it is done */
int app_test_hold(int key);             /* held RUN/OK/DOWN: run its test */
int app_test_key_inject(int key);       /* console injection: act at once */
void app_test_reset(void);              /* clear buttons + calibration */
void app_test_start_cal(void);          /* (re)arm the calibration wizard */
void app_test_trigger_run(void);        /* DAC -> probe trigger test */
void app_test_set_ref(uint32_t mv);     /* set/read the reference voltage */
uint32_t app_test_ref_mv(void);
void app_test_report(void);             /* print results on the console */
void app_test_draw(const ui_state_t *ui); /* only the gui task calls this */
void app_test_draw_run(const ui_state_t *ui); /* loop-test progress page */

void app_debug_report(void);   /* `tasks` console command */

#endif /* DSO510_RTOS_H */
