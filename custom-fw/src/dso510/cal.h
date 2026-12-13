#ifndef DSO510_CAL_H
#define DSO510_CAL_H

#include <stdint.h>

/*
 * Probe calibration (board/library layer).
 *
 * The values describe one front-end range: where the probe's quiescent level
 * sits in raw ADC counts and how many microvolts one raw count is worth at the
 * probe tip.  The capture pipeline applies them, so every consumer of
 * `scope_view_t` gets probe-referred millivolts instead of raw counts.
 */
typedef struct {
  int valid;             /* 1 = values below are usable */
  int range;             /* front-end range code the measurement used */
  int32_t bias;          /* raw ADC count at the probe's quiescent level */
  int32_t pp_counts;     /* peak-to-peak counts of the calibration signal */
  uint32_t ref_mvpp;     /* assumed peak-to-peak amplitude of that signal */
  int32_t uv_per_count;  /* probe-referred gain, uV per raw count */
  int32_t full_scale_mv; /* 255 raw counts in mV at this range */
  uint32_t when_ms;      /* millis() when the calibration was measured */
  uint32_t seq;          /* bumped on every set/clear (cache invalidation) */
} dso510_cal_t;

/* Create the calibration mutex; call once during bring-up, before tasks. */
int dso510_cal_init(void);

/* Snapshot / publish.  Both hold the lock only for the struct copy. */
void dso510_cal_get(dso510_cal_t *out);
void dso510_cal_set(const dso510_cal_t *in);
void dso510_cal_clear(void);
int dso510_cal_valid(void);

/*
 * Convert `count` raw samples into `out`:
 *   cal valid  -> probe-referred millivolts, zero at the calibrated bias
 *   no cal     -> the raw counts, unchanged
 * `cal` is a snapshot taken with dso510_cal_get(); no lock is taken here.
 */
void dso510_cal_apply(const dso510_cal_t *cal, const uint8_t *raw,
                      int16_t *out, uint32_t count);

#endif /* DSO510_CAL_H */
