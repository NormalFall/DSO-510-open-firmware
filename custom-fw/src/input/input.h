/*
 * Key input service for the DSO-510 (application layer, not the board layer).
 *
 * One task scans the scanned GPIO keys every INPUT_SCAN_MS, debounces them and
 * turns them into a single stream of edge events:
 *
 *   INPUT_EVENT_PRESS    a key went down
 *   INPUT_EVENT_RELEASE  it came back up
 *   INPUT_EVENT_CHORD    MODE+OK are down together (posted once per chord)
 *
 * There are deliberately no "short press" / "hold" / "long press" kinds.
 * Every event carries the timestamp of the press it belongs to, so the press
 * length is known on the release (`held_ms`) and can be followed while the key
 * is still down (`input_press_ms()` / `input_held_ms()`).  The gesture policy
 * therefore belongs to the consumer: the console task decides what a 2 s hold
 * means (start a test), what a 3 s hold means (reset), and where a
 * hold-to-repeat scroll would start - the input path never guesses.
 *
 * The module owns no UI state: it never takes the ui mutex and never redraws.
 * PWR (K1/PD2) is tracked here (it is part of the debounced state and of the
 * chord rule) but is never posted as an event: PD2 is EXINT2 and shuts the
 * board down directly, so power-off can never be delayed by a consumer.
 */

#ifndef DSO510_INPUT_H
#define DSO510_INPUT_H

#include <stdint.h>

/* Key codes (KEY_PWR..KEY_LEFT) and key_name(). */
#include "dso510.h"

/* Scan cadence and queue depth.  The queue drops events when it is full on
 * purpose: a consumer that is busy must not stall the scanner (the console is
 * inside a capture or the updater for a while), and the next press edge is
 * always a fresh, usable event. */
#define INPUT_SCAN_MS   10u
#define INPUT_QUEUE_LEN 16

/* Task layout for the scanner (see the task table in src/page/dso510_rtos.h). */
#define INPUT_TASK_NAME  "input"
#define INPUT_TASK_PRIO  2
#define INPUT_TASK_STACK 256u /* words */

typedef enum {
  INPUT_EVENT_PRESS = 0,   /* debounced press edge */
  INPUT_EVENT_RELEASE = 1, /* debounced release edge */
  INPUT_EVENT_CHORD = 2,   /* MODE+OK down together (posted once) */
} input_event_kind_t;

typedef struct {
  input_event_kind_t kind;
  int key;          /* key code (for CHORD: the key that completed it) */
  uint32_t down_ms; /* millis() of the press this event belongs to */
  uint32_t t_ms;    /* millis() when the event was produced */
  uint32_t held_ms; /* t_ms - down_ms: 0 for PRESS, press length for RELEASE */
} input_event_t;

/* Create the event queue.  Returns 0 on success, -1 if the heap is exhausted.
 * Call before the task is created. */
int input_init(void);

/* Task body: debounced scan + event queue (never returns). */
void input_task(void *arg);

/* Non-blocking receive from the consumer.  Returns 1 when an event was taken,
 * 0 when the queue is empty (also before input_init()). */
int input_receive(input_event_t *event);

/* Drop queued events (page switches, `keys flush`, test resets).  The scanner
 * keeps its per-key state, so a key that is still down is not re-reported. */
void input_flush(void);

/* millis() of the press that is currently down, 0 when the key is up (or when
 * `key` is out of range).  Use it to time a hold/repeat while the key is still
 * down; the value is a snapshot, so cache it if you need it twice. */
uint32_t input_press_ms(int key);

/* millis() - input_press_ms(key), 0 when the key is up. */
uint32_t input_held_ms(int key);

/* 1 while the debounced state says the key is down. */
int input_key_down(int key);

/* 1 while MODE and OK are both down (the chord gesture is in progress). */
int input_chord_down(void);

/* ------------------------------------------------------------------ */
/* Fake input (console debug / scripted tests)                        */
/* ------------------------------------------------------------------ */
/* Post synthetic edges through the same queue and the same published press
 * state as the scanner, so the console, its hold policy and the test pages
 * cannot tell them from a physical press.  Only the console task calls these
 * (the queue send is thread-safe, the one-writer rule for s_press_ms is not):
 * keep hands off the buttons while injecting, and do not inject PWR - PD2 is
 * EXINT2 and power-off stays a hardware path.  Return 0 on success, -1 when
 * the key is invalid/already in that state or the queue is full. */
int input_inject_press(int key);
int input_inject_release(int key);
/* Press MODE and OK together; the second press posts the CHORD (separate
 * `input_inject_press()` calls for the pair do the same). */
int input_inject_chord(void);

#endif /* DSO510_INPUT_H */
