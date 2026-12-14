/*
 * Battery + charger service (board/library layer).
 *
 * The pack is measured through the divider on PC3 = ADC1 channel 13, the
 * same channel the stock power monitor (FUN_08009408) uses.  The charger
 * status comes from PA8 (active low), and the capacity estimate uses the
 * stock voltage table plus the charger offset so plugging the cable in does
 * not move the percentage.
 *
 * The ADC owner task (the RTOS `house` task) calls battery_poll() once per
 * loop; the module keeps the 1 s cadence itself and publishes a snapshot.
 * Everything else (GUI, console, selftest) only reads that snapshot through
 * battery_snapshot(), battery_voltage_mv(), battery_percent_estimate() and
 * battery_charging(), so no other module touches ADC1 or PA8.
 */

#ifndef DSO510_BATTERY_H
#define DSO510_BATTERY_H

#include <stdint.h>

/* Pack voltage that produces a full-scale (4095) ADC reading.  The stock
 * app scales readings as if this were 3.3 V * 2 = 6600 mV, which reads ~8 %
 * high on this board (a full pack measured raw 2770 -> "4.47 V").
 *
 * Measured on hardware: with PA8 reporting "not charging" (pack at rest) the
 * divider sits at raw ~2770, and a full 1S Li-ion is 4.20 V, so
 *   4095 * 4200 / 2770 = 6210 mV.
 * Refine it against a multimeter if needed:
 *   battery                          -> raw count + ADC-pin mV
 *   BATTERY_FULLSCALE_MV = pack_mV * 4095 / raw
 */
#ifndef BATTERY_FULLSCALE_MV
#define BATTERY_FULLSCALE_MV 6200u
#endif

/* The charger holds the pack above its rest voltage: with USB plugged in the
 * divider reading jumps up by roughly 0.1 V before any charge is added.  A
 * capacity derived straight from the live voltage therefore moves by tens of
 * points the moment the cable is connected (the table steps are only
 * 30-60 mV).  While battery_charging() is true the table is applied to the
 * measured pack voltage minus this offset, i.e. to the estimated rest
 * voltage, so plugging and unplugging no longer moves the percentage.
 * Measured on this board.  Refine it by comparing `battery` with the cable in
 * and out:
 *   rest_mV = pack_mV(charging) - pack_mV(at rest)
 */
#ifndef BATTERY_CHARGER_OFFSET_MV
#define BATTERY_CHARGER_OFFSET_MV 100u
#endif

#define BATTERY_ADC_CHANNEL 13

/* One battery sample, as published by battery_poll(). */
typedef struct {
  int valid;          /* at least one sample has been taken */
  uint16_t raw;       /* ADC1 count */
  uint16_t raw_min;   /* range since boot (all samples this session) */
  uint16_t raw_max;
  uint32_t mv;        /* measured pack voltage */
  uint32_t rest_mv;   /* mv with the charger offset removed when charging */
  uint32_t pct;       /* estimated capacity in percent */
  int charging;       /* charger state at sample time */
  uint32_t age_ms;    /* age of the sample */
} battery_view_t;

/* Create the snapshot lock and bring ADC1 up.  Call once during bring-up,
 * before the tasks start.  0 = converter calibrated + primed. */
int battery_init(void);

/* ADC owner task only: sample once per second and publish the result.
 * Returns 1 when a new sample was taken, 0 when it is not due yet, and a
 * negative value if the conversion failed. */
int battery_poll(uint32_t now_ms);

/* Copy the latest sample (zeroed until the first one). */
void battery_snapshot(battery_view_t *out);

/* Current values from the latest sample.  0 until battery_poll() has run. */
uint32_t battery_voltage_mv(void);        /* measured pack voltage */
uint32_t battery_percent_estimate(void);  /* capacity, charger-aware */

/* PA8 charger/USB detect (active low).  Live pin read; the snapshot stores
 * the state that was in effect when the sample was taken. */
int battery_charging(void);

/* Low-level helpers.  battery_read() is only called by the ADC owner task. */
int battery_read(uint16_t *raw);          /* one conversion, 0 = ok */
uint32_t battery_adc_mv(uint16_t raw);    /* ADC pin voltage, 3.3 V ref */
uint32_t battery_mv(uint16_t raw);        /* pack voltage, divider applied */
uint32_t battery_percent(uint32_t mv);    /* stock voltage table, at rest */
/* Same table applied to mv - BATTERY_CHARGER_OFFSET_MV: use this while the
 * charger is attached so the capacity does not jump on plug/unplug. */
uint32_t battery_percent_charging(uint32_t mv);
int battery_selftest(void);               /* table/scaling self-check, 0 = ok */

#endif /* DSO510_BATTERY_H */
