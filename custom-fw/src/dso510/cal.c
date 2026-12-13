/*
 * Probe calibration, owned by the board/library layer.
 *
 * The calibration describes how a raw 8-bit sample from the external ADC maps
 * to a probe-referred voltage at the front-end range it was measured on:
 *
 *   mv = (raw - bias) * uv_per_count / 1000
 *
 * The capture pipeline (the `scope` task) takes a snapshot of this state with
 * dso510_cal_get(), applies it to the raw buffer with dso510_cal_apply() and
 * only then publishes the result - so the calibration mutex is held for a
 * 40-byte copy, never while a buffer is being converted.
 *
 * Anything that consumes samples (GUI, CSV, `scope`, the test page) therefore
 * sees the calibrated values and does not need to know about the calibration.
 *
 * Locking rules:
 *   - never hold the calibration lock across a capture, a ui_state operation
 *     or console output;
 *   - never take the ui lock from inside this module;
 *   - the test page publishes results with dso510_cal_set() and reads them
 *     back through the ui_state mirror that the GUI task refreshes.
 */

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#include "cal.h"

static dso510_cal_t s_cal;
static SemaphoreHandle_t s_cal_lock;

int dso510_cal_init(void)
{
  s_cal_lock = xSemaphoreCreateMutex();
  if (s_cal_lock == NULL) {
    return -1;
  }
  s_cal = (dso510_cal_t){0};
  return 0;
}

void dso510_cal_get(dso510_cal_t *out)
{
  if (out == NULL) {
    return;
  }
  if (s_cal_lock == NULL) {
    /* Before dso510_cal_init(): bring-up code only, no concurrency yet. */
    *out = s_cal;
    return;
  }
  (void)xSemaphoreTake(s_cal_lock, portMAX_DELAY);
  *out = s_cal;
  (void)xSemaphoreGive(s_cal_lock);
}

void dso510_cal_set(const dso510_cal_t *in)
{
  if (in == NULL) {
    return;
  }
  if (s_cal_lock != NULL) {
    (void)xSemaphoreTake(s_cal_lock, portMAX_DELAY);
  }
  s_cal = *in;
  s_cal.seq++;
  if (s_cal_lock != NULL) {
    (void)xSemaphoreGive(s_cal_lock);
  }
}

void dso510_cal_clear(void)
{
  if (s_cal_lock != NULL) {
    (void)xSemaphoreTake(s_cal_lock, portMAX_DELAY);
  }
  uint32_t seq = s_cal.seq;
  s_cal = (dso510_cal_t){0};
  s_cal.seq = seq + 1u;
  if (s_cal_lock != NULL) {
    (void)xSemaphoreGive(s_cal_lock);
  }
}

int dso510_cal_valid(void)
{
  dso510_cal_t cal;
  dso510_cal_get(&cal);
  return cal.valid;
}

void dso510_cal_apply(const dso510_cal_t *cal, const uint8_t *raw,
                      int16_t *out, uint32_t count)
{
  if (raw == NULL || out == NULL) {
    return;
  }

  if (cal == NULL || !cal->valid || cal->uv_per_count == 0) {
    /* No calibration: published samples stay in raw ADC counts. */
    for (uint32_t i = 0; i < count; i++) {
      out[i] = (int16_t)raw[i];
    }
    return;
  }

  const int32_t bias = cal->bias;
  const int32_t uv = cal->uv_per_count;

  for (uint32_t i = 0; i < count; i++) {
    int32_t delta = (int32_t)raw[i] - bias;
    /* Round to the nearest millivolt instead of truncating toward zero. */
    int32_t mv = (delta * uv + (delta >= 0 ? 500 : -500)) / 1000;
    out[i] = (int16_t)mv;
  }
}
