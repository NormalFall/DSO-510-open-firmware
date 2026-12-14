/*
 * Battery + charger service, owned by the board/library layer.
 *
 * See battery.h for the API and the capacity/charger-offset rules.  This file
 * owns:
 *   - ADC1 channel 13 (PC3), including the re-init path that survives an
 *     in-app update without resetting peripherals;
 *   - the PA8 charger detect;
 *   - the stock capacity table and the charger offset compensation;
 *   - the once-per-second sample cadence and the published snapshot.
 *
 * Locking:
 *   - `s_lock` only guards the published snapshot and is held for a struct
 *     copy, never across a conversion;
 *   - battery_poll() is called by the ADC owner task (the RTOS `house` task)
 *     and never takes the ui lock, so readers may call battery_snapshot()
 *     while holding it (lock order: ui -> battery);
 *   - battery_read() must not be called from another task or an interrupt.
 */

#include "FreeRTOS.h"
#include "semphr.h"

#include "dso510.h"
#include "battery.h"

#include <stddef.h>

/* Voltage -> capacity table recovered from the stock power monitor
 * (thresholds at 0x08009740..0x08009780, single Li-ion cell).  A reading
 * strictly above a threshold takes that level. */
static const struct {
  uint16_t mv;
  uint8_t pct;
} s_batt_table[] = {
    {4060u, 100u}, {3980u, 90u}, {3920u, 80u}, {3870u, 70u},
    {3820u, 60u},  {3790u, 50u}, {3770u, 40u}, {3740u, 30u},
    {3680u, 15u},
};

static SemaphoreHandle_t s_lock;

static struct {
  battery_view_t view;
  uint32_t sample_ms;   /* millis() of the latest sample */
  uint32_t next_ms;     /* when the next sample is due */
  int started;          /* cadence initialised */
} s_batt;

int battery_charging(void)
{
  /* PA8 is active-low on the DSO-510: the stock battery monitor treats
   * GPIOA.IDT bit 8 == 0 as charger/USB present. */
  return (((GPIOA->idt >> 8) & 1u) == 0u) ? 1 : 0;
}

/*
 * Battery voltage: ADC1 channel 13 on PC3, through the on-board divider.
 * The sequence below is the one the stock power monitor (FUN_08009408) and
 * the stock bring-up use: one conversion (OSN1 = channel 13) with the
 * longest sample time, ordinary group triggered by software.
 */
int battery_init(void)
{
  /* Bring-up runs before the scheduler, so publish a clean snapshot without
   * taking the (possibly not yet created) lock. */
  s_batt.view = (battery_view_t){0};
  s_batt.sample_ms = 0u;
  s_batt.next_ms = 0u;
  s_batt.started = 0;

  if (s_lock == NULL) {
    s_lock = xSemaphoreCreateMutex();
    if (s_lock == NULL) {
      return -1;                    /* no snapshot lock, no service */
    }
  }

  CRM_APB2EN |= CRM_APB2EN_GPIOC | CRM_APB2EN_ADC1;

  /* PC3 = ADC1_IN13.  Analog mode, no pull-up. */
  gpio_config(GPIOC, 1u << 3, GPIO_CFG_ANALOG);

  /* ADCDIV = 2: PCLK2 / 6 = 20 MHz ADC clock (same value as stock main). */
  uint32_t cfg = CRM_CFG;
  cfg &= ~(3u << 14);
  cfg |= (2u << 14);
  cfg &= ~(1u << 28);
  CRM_CFG = cfg;

  /* Drop ADC1 back to a known state first.  An in-app update jumps straight
   * into the new image without resetting peripherals, so the previous image
   * may have left the converter enabled, converting and calibrated.  Doing
   * that with conversions in flight corrupts the calibration (observed on
   * hardware: a 2.27 V input read back as 47 mV after a re-flash). */
  ADC1->ctrl1 = 0u;
  ADC1->ctrl2 = 0u;
  ADC1->sts = 0u;
  delay_ms(1);

  ADC1->ctrl1 |= ADC_CTRL1_SQEN;     /* sequence mode */
  ADC1->ctrl2 &= ~ADC_CTRL2_DTALIGN; /* right aligned 12-bit result */
  ADC1->osq1 = (ADC1->osq1 & ~ADC_OSQ1_OCLEN_MASK) | ADC_OSQ1_OCLEN(0);
  ADC1->spt1 |= ADC_SPT1_CSPT(BATTERY_ADC_CHANNEL, 7); /* 239.5 cycles */
  ADC1->osq3 = (ADC1->osq3 & ~0x1Fu) | ADC_OSQ3_OSN1(BATTERY_ADC_CHANNEL);
  ADC1->ctrl2 &= ~ADC_CTRL2_OCTESEL_H;
  ADC1->ctrl2 |= ADC_CTRL2_OCTESEL_L(7); /* trigger source 7, as stock */
  ADC1->ctrl2 |= ADC_CTRL2_OCTEN;
  ADC1->ctrl2 |= ADC_CTRL2_ADCEN;
  delay_ms(1);                       /* tSTAB before calibration */

  int rc = 0;

  ADC1->ctrl2 |= ADC_CTRL2_ADCALINIT;
  for (uint32_t i = 0; i < 100000u && (ADC1->ctrl2 & ADC_CTRL2_ADCALINIT); i++) {
  }
  if ((ADC1->ctrl2 & ADC_CTRL2_ADCALINIT) != 0u) {
    rc = -2;                        /* calibration init never finished */
  }
  ADC1->ctrl2 |= ADC_CTRL2_ADCAL;
  for (uint32_t i = 0; i < 100000u && (ADC1->ctrl2 & ADC_CTRL2_ADCAL); i++) {
  }
  if ((ADC1->ctrl2 & ADC_CTRL2_ADCAL) != 0u) {
    rc = -3;                        /* calibration never finished */
  }

  /* Prime the pipeline so the first real sample is not a reset value. */
  uint16_t dummy = 0u;
  if (rc == 0 && battery_read(&dummy) != 0) {
    rc = -4;                        /* converter does not produce OCCE */
  }
  return rc;
}

int battery_read(uint16_t *raw)
{
  if (raw == NULL) {
    return -1;
  }

  /* Clear OCCE (AT32 status flags are cleared by writing 0), then request
   * one conversion of the ordinary group through the software trigger. */
  ADC1->sts = 0u;
  ADC1->ctrl2 |= ADC_CTRL2_OCSWTRG;

  uint32_t start = millis();
  while ((ADC1->sts & ADC_STS_OCCE) == 0u) {
    if ((millis() - start) > 20u) {
      return -2;
    }
  }

  *raw = (uint16_t)(ADC1->odt & 0xFFFFu);
  return 0;
}

uint32_t battery_adc_mv(uint16_t raw)
{
  /* 12-bit conversion against the 3.3 V analog supply. */
  return ((uint32_t)raw * 3300u + 2047u) / 4095u;
}

uint32_t battery_mv(uint16_t raw)
{
  /* Scale the count straight to pack millivolts: BATTERY_FULLSCALE_MV is
   * the pack voltage at raw == 4095 (divider ratio folded in). */
  return ((uint32_t)raw * BATTERY_FULLSCALE_MV + 2047u) / 4095u;
}

uint32_t battery_percent(uint32_t mv)
{
  for (size_t i = 0; i < sizeof(s_batt_table) / sizeof(s_batt_table[0]); i++) {
    if (mv > s_batt_table[i].mv) {
      return s_batt_table[i].pct;
    }
  }
  return 5u;
}

uint32_t battery_percent_charging(uint32_t mv)
{
  /* The charger lifts the pack terminal voltage by BATTERY_CHARGER_OFFSET_MV,
   * so feed the table the rest-voltage estimate instead of the live reading.
   * Without this the capacity leapt up as soon as USB was connected. */
  return battery_percent(mv > BATTERY_CHARGER_OFFSET_MV
                             ? mv - BATTERY_CHARGER_OFFSET_MV
                             : 0u);
}

int battery_poll(uint32_t now_ms)
{
  int due;

  if (s_lock == NULL) {
    return -1;                      /* battery_init() has not run */
  }

  (void)xSemaphoreTake(s_lock, portMAX_DELAY);
  if (!s_batt.started) {
    s_batt.started = 1;
    s_batt.next_ms = now_ms;        /* first sample right away */
  }
  due = (int32_t)(now_ms - s_batt.next_ms) >= 0;
  if (due) {
    s_batt.next_ms = now_ms + 1000u; /* 1 Hz, like the stock power monitor */
  }
  (void)xSemaphoreGive(s_lock);

  if (!due) {
    return 0;
  }

  uint16_t raw = 0;
  if (battery_read(&raw) != 0) {
    return -2;
  }

  int charging = battery_charging();
  uint32_t mv = battery_mv(raw);
  uint32_t rest = mv;
  if (charging) {
    rest = (mv > BATTERY_CHARGER_OFFSET_MV) ? mv - BATTERY_CHARGER_OFFSET_MV
                                            : 0u;
  }
  uint32_t pct = charging ? battery_percent_charging(mv)
                          : battery_percent(mv);

  (void)xSemaphoreTake(s_lock, portMAX_DELAY);
  battery_view_t *v = &s_batt.view;
  if (!v->valid || raw < v->raw_min) {
    v->raw_min = raw;
  }
  if (!v->valid || raw > v->raw_max) {
    v->raw_max = raw;
  }
  v->valid = 1;
  v->raw = raw;
  v->mv = mv;
  v->rest_mv = rest;
  v->pct = pct;
  v->charging = charging;
  v->age_ms = 0u;
  s_batt.sample_ms = now_ms;
  (void)xSemaphoreGive(s_lock);
  return 1;
}

void battery_snapshot(battery_view_t *out)
{
  if (out == NULL) {
    return;
  }
  if (s_lock == NULL) {
    /* Before battery_init(): bring-up only, no concurrency yet. */
    *out = (battery_view_t){0};
    return;
  }

  (void)xSemaphoreTake(s_lock, portMAX_DELAY);
  *out = s_batt.view;
  uint32_t sample_ms = s_batt.sample_ms;
  (void)xSemaphoreGive(s_lock);

  out->age_ms = out->valid ? (millis() - sample_ms) : 0u;
}

uint32_t battery_voltage_mv(void)
{
  battery_view_t v;
  battery_snapshot(&v);
  return v.valid ? v.mv : 0u;
}

uint32_t battery_percent_estimate(void)
{
  battery_view_t v;
  battery_snapshot(&v);
  return v.valid ? v.pct : 0u;
}

int battery_selftest(void)
{
  /* Scaling invariants. */
  if (battery_mv(0u) != 0u) {
    return -1;
  }
  if (battery_mv(4095u) != BATTERY_FULLSCALE_MV) {
    return -2;
  }
  if (battery_adc_mv(0u) != 0u || battery_adc_mv(4095u) != 3300u) {
    return -3;
  }

  /* Every threshold must be exclusive: mv > threshold takes that level,
   * mv == threshold falls through to the next one. */
  const size_t levels = sizeof(s_batt_table) / sizeof(s_batt_table[0]);
  for (size_t i = 0; i < levels; i++) {
    uint32_t below = (i + 1u < levels) ? s_batt_table[i + 1u].pct : 5u;
    if (battery_percent(s_batt_table[i].mv + 1u) != s_batt_table[i].pct) {
      return -4;
    }
    if (battery_percent(s_batt_table[i].mv) != below) {
      return -5;
    }
  }

  /* The charger-offset variant must behave identically on rest voltage, and
   * must clamp instead of underflowing near 0 V. */
  if (battery_percent_charging(0u) != battery_percent(0u) ||
      battery_percent_charging(BATTERY_CHARGER_OFFSET_MV) != battery_percent(0u)) {
    return -6;
  }
  for (size_t i = 0; i < levels; i++) {
    uint32_t rest = (uint32_t)s_batt_table[i].mv + BATTERY_CHARGER_OFFSET_MV;
    uint32_t below = (i + 1u < levels) ? s_batt_table[i + 1u].pct : 5u;
    if (battery_percent_charging(rest + 1u) != s_batt_table[i].pct) {
      return -7;
    }
    if (battery_percent_charging(rest) != below) {
      return -8;
    }
  }
  return 0;
}
