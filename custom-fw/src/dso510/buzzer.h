/*
 * Buzzer (board/library layer).
 *
 * The piezo is driven by TMR11 channel 1 on PB9.  This module owns the TMR11
 * clock enable, PB9's alternate-function setup, the PWM configuration and the
 * compare value that actually sounds the buzzer - nothing else in the
 * firmware should touch TMR11 or PB9.
 *
 * The tone is a 50 % square wave at ~2 kHz (240 MHz / (DIV + 1) = 200 kHz
 * counter clock, / (PR + 1) = 2 kHz update rate), which is what the stock
 * bring-up (FUN_08019F38) programmes.  The stock app leaves C1DT at 0 and only
 * pulses it for key beeps, so the buzzer is silent after buzzer_init().
 */

#ifndef DSO510_BUZZER_H
#define DSO510_BUZZER_H

#include <stdint.h>

/* Configure PB9/TMR11 and leave the buzzer silent.  Call once during
 * bring-up, after the clocks are up. */
void buzzer_init(void);

/* Steady tone. */
void buzzer_on(void);

/* Silence.  Safe to call from anywhere, including the power-off path. */
void buzzer_off(void);

/* One beep of `ms` milliseconds.  Blocking (delay_ms), like the stock key
 * beep: do not call it from an interrupt or while holding a lock. */
void buzzer_beep(uint32_t ms);

/* 1 while the buzzer is sounding. */
int buzzer_is_on(void);

#endif /* DSO510_BUZZER_H */
