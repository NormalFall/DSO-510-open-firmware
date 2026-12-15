/*
 * Key input service for the DSO-510.  See input.h for the contract.
 *
 * This is the only task that scans the key pins and the only producer of key
 * events; the consumer (the console task) never polls a pin.  The scanner
 * debounces, timestamps and posts edges - nothing else.  In particular it does
 * not decide what a hold means: `KEY_HOLD_MS` / `KEY_LONG_MS` are the
 * consumer's business now.
 */

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

#include "dso510.h"
#include "input.h"

/* Per-key debounced state.  keys_scan() supplies the debounced press edge;
 * this task tracks the release edge and keeps the press timestamp. */
typedef struct {
  uint8_t down;      /* press edge seen by this task */
  uint8_t up_count;  /* consecutive release samples (INPUT_SCAN_MS each) */
  uint32_t down_ms;  /* millis() of the press (never 0) */
} key_state_t;

static QueueHandle_t s_queue;
static key_state_t s_keys[KEY_LEFT + 1];

/* Published press timestamps: millis() of the press while the key is down,
 * 0 while it is up.  A word write is atomic on Cortex-M4, so a consumer can
 * read this without a lock; the scanner is the only writer. */
static volatile uint32_t s_press_ms[KEY_LEFT + 1];

static int s_chord_sent;
static int s_pwr_armed;
static int s_pwr_up_ticks;

/* ------------------------------------------------------------------ */
/* Queue                                                              */
/* ------------------------------------------------------------------ */
int input_init(void)
{
  s_queue = xQueueCreate(INPUT_QUEUE_LEN, sizeof(input_event_t));
  return s_queue == NULL ? -1 : 0;
}

int input_receive(input_event_t *event)
{
  if (s_queue == NULL) {
    return 0;
  }
  return xQueueReceive(s_queue, event, 0) == pdTRUE ? 1 : 0;
}

void input_flush(void)
{
  if (s_queue != NULL) {
    (void)xQueueReset(s_queue);
  }
}

static int post(input_event_kind_t kind, int key, uint32_t down_ms)
{
  input_event_t ev;

  if (s_queue == NULL) {
    return 0;
  }

  ev.kind = kind;
  ev.key = key;
  ev.down_ms = down_ms;
  ev.t_ms = millis();
  ev.held_ms = (kind == INPUT_EVENT_PRESS) ? 0u : (ev.t_ms - down_ms);
  /* Full queue: drop the event, never block the scanner. */
  return xQueueSend(s_queue, &ev, 0) == pdTRUE ? 1 : 0;
}

/* ------------------------------------------------------------------ */
/* Query API (any task)                                               */
/* ------------------------------------------------------------------ */
static int key_valid(int key)
{
  return key >= KEY_PWR && key <= KEY_LEFT;
}

uint32_t input_press_ms(int key)
{
  return key_valid(key) ? s_press_ms[key] : 0u;
}

uint32_t input_held_ms(int key)
{
  uint32_t down = input_press_ms(key);
  return down == 0u ? 0u : millis() - down;
}

int input_key_down(int key)
{
  return input_press_ms(key) != 0u;
}

int input_chord_down(void)
{
  return input_key_down(KEY_MODE) && input_key_down(KEY_OK);
}

/* ------------------------------------------------------------------ */
/* Fake input (console debug / scripted tests)                        */
/* ------------------------------------------------------------------ */
/* The scanner only clears s_press_ms for keys it saw go down itself
 * (s_keys[code].down), so an injected press stays down until the matching
 * input_inject_release().  A physical press of the same key in that window
 * overwrites the timestamp; fake input is a debug facility, not a second
 * input source, and the console tells the caller to keep hands off. */
static int inject_key_valid(int key)
{
  return key >= KEY_RUN && key <= KEY_LEFT;
}

/* Separate `key press MODE` / `key press OK` must become one CHORD just like
 * two physical presses do; this is the injection-side twin of s_chord_sent. */
static int s_inject_chord_sent;

/* Keys whose press timestamp came from injection, so `key release` can never
 * clear a physical press the host did not make.  The scanner clears the flag
 * when it takes the key over with a real press. */
static uint8_t s_fake_down[KEY_LEFT + 1];

int input_inject_press(int key)
{
  if (!inject_key_valid(key) || s_press_ms[key] != 0u) {
    return -1;
  }

  uint32_t now = millis();
  if (now == 0u) {
    now = 1u; /* 0 means "up" */
  }

  if (!post(INPUT_EVENT_PRESS, key, now)) {
    return -1;
  }
  s_press_ms[key] = now;
  s_fake_down[key] = 1;

  if (key == KEY_MODE || key == KEY_OK) {
    if (s_press_ms[KEY_MODE] != 0u && s_press_ms[KEY_OK] != 0u) {
      if (!s_inject_chord_sent &&
          post(INPUT_EVENT_CHORD, KEY_OK, s_press_ms[KEY_OK])) {
        s_inject_chord_sent = 1;
      }
    } else {
      s_inject_chord_sent = 0;
    }
  }
  return 0;
}

int input_inject_release(int key)
{
  if (!inject_key_valid(key) || !s_fake_down[key]) {
    return -1;
  }

  uint32_t down = s_press_ms[key];
  if (down == 0u) {
    return -1;
  }

  if (!post(INPUT_EVENT_RELEASE, key, down)) {
    return -1;
  }
  s_press_ms[key] = 0u;
  s_fake_down[key] = 0;

  if (!input_chord_down()) {
    s_inject_chord_sent = 0;
  }
  return 0;
}

int input_inject_chord(void)
{
  /* Refuse if either key is already down: releasing it below would clear a
   * press this call did not make (fake or physical). */
  if (s_press_ms[KEY_MODE] != 0u || s_press_ms[KEY_OK] != 0u) {
    return -1;
  }

  /* The second press posts the CHORD (same order as the scanner), so both
   * edges are followed by one chord event and both keys stay down until the
   * caller releases them. */
  int mode_ok = (input_inject_press(KEY_MODE) == 0);
  int ok_ok = (input_inject_press(KEY_OK) == 0);
  if (!mode_ok || !ok_ok) {
    if (mode_ok) {
      (void)input_inject_release(KEY_MODE);
    }
    if (ok_ok) {
      (void)input_inject_release(KEY_OK);
    }
    return -1;
  }
  if (!s_inject_chord_sent) {
    /* The two edges are queued but the CHORD was dropped (full queue): do not
     * leave the pair pressed. */
    (void)input_inject_release(KEY_MODE);
    (void)input_inject_release(KEY_OK);
    return -1;
  }
  return 0;
}

/* ------------------------------------------------------------------ */
/* Scanner task                                                       */
/* ------------------------------------------------------------------ */
void input_task(void *arg)
{
  (void)arg;
  TickType_t last_wake = xTaskGetTickCount();

  for (;;) {
    vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(INPUT_SCAN_MS));

    uint32_t now = millis();
    if (now == 0u) {
      now = 1u; /* 0 means "up" */
    }

    /* Debounced press edges come from keys_scan(); it reports one key per
     * call, so drain it (two keys can go down in the same tick). */
    int code;
    while ((code = keys_scan()) != 0) {
      if (!key_valid(code) || s_keys[code].down) {
        continue;
      }

      key_state_t *k = &s_keys[code];
      k->down = 1;
      k->up_count = 0;
      k->down_ms = now;
      s_press_ms[code] = now;
      s_fake_down[code] = 0; /* a real press supersedes an injected one */

      /* PWR (K1) is tracked but not posted: its pin is EXINT2 and shuts the
       * board down in the interrupt handler, so no event may delay it. */
      if (code != KEY_PWR) {
        post(INPUT_EVENT_PRESS, code, now);
      }
    }

    /* Chord: MODE+OK down together, posted once when the second key goes
     * down.  Uses the debounced per-key state (not a raw read), so contact
     * bounce cannot post the chord twice.  Suppressing holds for the pair is
     * the consumer's job (input_chord_down()). */
    int chord = s_keys[KEY_MODE].down && s_keys[KEY_OK].down;
    if (chord && !s_chord_sent) {
      s_chord_sent = 1;
      post(INPUT_EVENT_CHORD, KEY_OK, s_keys[KEY_OK].down_ms);
    } else if (!chord) {
      s_chord_sent = 0;
    }

    /* Release edges come from the raw pin state.  Two low samples (2 x
     * INPUT_SCAN_MS) are needed, so contact bounce cannot post a release
     * early and split one press into two events. */
    for (code = KEY_PWR; code <= KEY_LEFT; code++) {
      key_state_t *k = &s_keys[code];
      if (!k->down) {
        continue;
      }

      if (key_is_down(code)) {
        k->up_count = 0;
        continue;
      }

      if (++k->up_count < 2u) {
        continue;
      }

      k->down = 0;
      s_press_ms[code] = 0u;
      s_fake_down[code] = 0;
      if (!input_chord_down()) {
        s_inject_chord_sent = 0;
      }

      /* PWR is not an event (see above); its release only re-arms EXINT2. */
      if (code != KEY_PWR) {
        post(INPUT_EVENT_RELEASE, code, k->down_ms);
      }
    }

    /* PWR is an EXINT, not an event.  Arm it only once the pin has been seen
     * released for two scans (2 x INPUT_SCAN_MS), so the press and the
     * release bounce while powering the board on cannot shut it down again. */
    if (!s_pwr_armed) {
      if (!key_is_down(KEY_PWR) && !s_keys[KEY_PWR].down) {
        if (++s_pwr_up_ticks >= 2) {
          if (power_key_arm()) {
            s_pwr_armed = 1;
          } else {
            s_pwr_up_ticks = 0; /* mux not ready / pin changed: retry */
          }
        }
      } else {
        s_pwr_up_ticks = 0;
      }
    }
  }
}
