/*
 * Buzzer on TMR11 channel 1 / PB9.  See buzzer.h for the API.
 *
 * This file owns every access to TMR11: the backlight bring-up no longer
 * touches it, and the power-off path goes through buzzer_off().
 */

#include "regs.h"
#include "dso510.h"
#include "buzzer.h"

/* TMR11 CH1 output on PB9. */
#define BUZZER_PIN       (1u << 9)
#define BUZZER_TMR       TMR11
#define BUZZER_CRM_CLKEN CRM_APB2EN_TMR11

/* 240 MHz / (1199 + 1) = 200 kHz counter clock, / (99 + 1) = 2 kHz tone. */
#define BUZZER_DIV       1199u
#define BUZZER_PR        99u
/* 50 % of PR + 1: loudest square wave.  0 = silent. */
#define BUZZER_C1DT_ON   50u

void buzzer_init(void)
{
  CRM_APB2EN |= CRM_APB2EN_GPIOB | BUZZER_CRM_CLKEN;

  gpio_config(GPIOB, BUZZER_PIN, GPIO_CFG_AF_PP);

  BUZZER_TMR->c1dt = 0; /* silent until asked to beep */
  BUZZER_TMR->div = BUZZER_DIV;
  BUZZER_TMR->pr = BUZZER_PR;
  BUZZER_TMR->swevt = 1;
  BUZZER_TMR->ctrl2 = (BUZZER_TMR->ctrl2 & ~0x100u) | 0x100u;
  BUZZER_TMR->cm1 |= 0x70u;
  BUZZER_TMR->cctrl |= 3u;
  BUZZER_TMR->brk |= 0x8000u;
  BUZZER_TMR->ctrl1 = (BUZZER_TMR->ctrl1 & ~0x70u) | 1u;
}

void buzzer_on(void)
{
  BUZZER_TMR->c1dt = BUZZER_C1DT_ON;
}

void buzzer_off(void)
{
  BUZZER_TMR->c1dt = 0;
}

void buzzer_beep(uint32_t ms)
{
  if (ms == 0u) {
    return;
  }
  buzzer_on();
  delay_ms(ms);
  buzzer_off();
}

int buzzer_is_on(void)
{
  return BUZZER_TMR->c1dt != 0u;
}
