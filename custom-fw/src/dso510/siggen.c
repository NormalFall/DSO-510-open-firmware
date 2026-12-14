/*
 * Signal generator (DAC1/TMR6/DMA2 C3).  See siggen.h for the API and the
 * ownership rules; the register values come from `FUN_0801B80C` /
 * `FUN_0801B8DC` (docs/notes/peripheral-layout.md section 7).
 *
 * Locking: `s_lock` guards the settings, the applied state and the hardware
 * programming (nothing inside takes longer than a few microseconds and no
 * blocking call is made while it is held).  The DMA liveness probe runs
 * outside the lock because it delays 5 ms.
 */

#include "FreeRTOS.h"
#include "semphr.h"

#include "regs.h"
#include "dso510.h"
#include "siggen.h"

#include <stddef.h>
#include <string.h>

/* Aperiodic system clock, see dso510.c: PLL 240 MHz, APB1/APB2 120 MHz. */
#define SIGGEN_TIMER_CLK_HZ 240000000u

/* DMA2 channel 3 control: chen, mem->periph, loop, minc, 32/16-bit sizes.
 * DAC1 is hard-wired to this channel, so the flexible request mux
 * (DMA_SRC_SEL1 bit 24) must stay off - see the note in siggen_init(). */
#define SIGGEN_DMA2_C3_CTRL 0x06B1u
/* Rate test: loop mode and memory increment both off, so the channel keeps
 * reading the first table entry.  With MINCM left on it would walk past the
 * end of the 100-entry table, and because the table is in RAM (the stock one
 * was in flash) that is a bus error about 31k transfers in - which is exactly
 * what made dacrate report a bogus ~10 kHz instead of the real ~100 kHz. */
#define SIGGEN_DMA2_C3_ONE_SHOT 0x0611u

/* Shape table units: s_shape[] holds a unit-amplitude sine in +/-SHAPE_Q. */
#define SHAPE_Q 4096
#define DAC_MID 2048

/* Sine reference: the 100-entry table the firmware used before this module
 * existed (12-bit codes, +/-1800 around mid-scale).  Converted once into
 * s_shape, and every other waveform is derived from that. */
static const uint16_t s_sine_ref[SIGGEN_SAMPLES] = {
    0x800, 0x871, 0x8E1, 0x951, 0x9BF, 0xA2C, 0xA96, 0xAFE, 0xB63, 0xBC4,
    0xC22, 0xC7B, 0xCD0, 0xD20, 0xD6A, 0xDB0, 0xDEF, 0xE29, 0xE5C, 0xE89,
    0xEAF, 0xECF, 0xEE8, 0xEF9, 0xF04, 0xF08, 0xF04, 0xEF9, 0xEE8, 0xECF,
    0xEAF, 0xE89, 0xE5C, 0xE29, 0xDEF, 0xDB0, 0xD6A, 0xD20, 0xCD0, 0xC7B,
    0xC22, 0xBC4, 0xB63, 0xAFE, 0xA96, 0xA2C, 0x9BF, 0x951, 0x8E1, 0x871,
    0x800, 0x78E, 0x71E, 0x6AE, 0x640, 0x5D3, 0x569, 0x501, 0x49C, 0x43B,
    0x3DD, 0x384, 0x32F, 0x2DF, 0x295, 0x24F, 0x210, 0x1D6, 0x1A3, 0x176,
    0x150, 0x130, 0x117, 0x106, 0x0FB, 0x0F8, 0x0FB, 0x106, 0x117, 0x130,
    0x150, 0x176, 0x1A3, 0x1D6, 0x210, 0x24F, 0x295, 0x2DF, 0x32F, 0x384,
    0x3DD, 0x43B, 0x49C, 0x501, 0x569, 0x5D3, 0x640, 0x6AE, 0x71E, 0x78E,
};

static int16_t s_shape[SIGGEN_SAMPLES];  /* unit sine, +/-SHAPE_Q */
static uint16_t s_table[SIGGEN_SAMPLES]; /* DAC codes, the DMA source */

static SemaphoreHandle_t s_lock;

/* Bring-up runs before the scheduler, where a mutex is pointless (there is no
 * concurrency yet).  Same pattern as delay_ms() in rtos_time.c. */
static void siggen_lock(void)
{
  if (s_lock != NULL &&
      xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
    (void)xSemaphoreTake(s_lock, portMAX_DELAY);
  }
}

static void siggen_unlock(void)
{
  if (s_lock != NULL &&
      xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
    (void)xSemaphoreGive(s_lock);
  }
}

static struct {
  /* Configuration (what the caller asked for). */
  siggen_wave_t wave;
  uint32_t hz;
  uint32_t mv;
  uint32_t duty;
  int running;

  /* Applied hardware state. */
  uint32_t div;
  uint32_t pr;
  uint32_t seq;

  /* DMA supervision (manager task only). */
  int dma;
  uint32_t start_ms;
  uint32_t sw_idx;
} s_sig;

/* ------------------------------------------------------------------ */
/* Waveform synthesis                                                 */
/* ------------------------------------------------------------------ */

static void shape_init(void)
{
  for (uint32_t i = 0; i < SIGGEN_SAMPLES; i++) {
    int32_t d = (int32_t)s_sine_ref[i] - DAC_MID;
    s_shape[i] = (int16_t)((d * SHAPE_Q) / 1800);
  }
}

static int32_t clamp_i32(int32_t v, int32_t lo, int32_t hi)
{
  if (v < lo) {
    return lo;
  }
  if (v > hi) {
    return hi;
  }
  return v;
}

/*
 * Synthesise one period into s_table.  `mv` is peak-to-peak into the DAC's
 * 0..SIGGEN_VREF_MV window, `duty` is the high time of the square/sink pulse
 * in percent.
 *
 * Sine, square, the reverse staircase and the sawtooth are bipolar around
 * mid-scale; the rectified shapes (full/half wave), the Lorentz peak and the
 * sink pulse sit on the bottom of the amplitude window (they are not
 * symmetrical, so centring them would clip).
 */
static void table_build(siggen_wave_t wave, uint32_t mv, uint32_t duty)
{
  int32_t amp = (int32_t)((mv * 4095u) / SIGGEN_VREF_MV); /* counts p-p */
  amp = clamp_i32(amp, 0, 4095);
  int32_t half = amp / 2;
  int32_t bottom = DAC_MID - half;
  int32_t high = ((int32_t)SIGGEN_SAMPLES * (int32_t)duty) / 100;

  for (int32_t i = 0; i < (int32_t)SIGGEN_SAMPLES; i++) {
    int32_t v;

    switch (wave) {
    case SIGGEN_SINE:
      v = DAC_MID + (s_shape[i] * half) / SHAPE_Q;
      break;

    case SIGGEN_SQUARE:
      v = (i < high) ? DAC_MID + half : DAC_MID - half;
      break;

    case SIGGEN_FULL: { /* |sin|, full swing over the amplitude window */
      int32_t b = s_shape[i];
      if (b < 0) {
        b = -b;
      }
      v = bottom + (b * amp) / SHAPE_Q;
      break;
    }

    case SIGGEN_REV_STEP: { /* descending 4-level staircase */
      int32_t level = 3 - 2 * ((i * 4) / (int32_t)SIGGEN_SAMPLES); /* +3..-3 */
      v = DAC_MID + (level * half) / 3;
      break;
    }

    case SIGGEN_SAWTOOTH: /* -half .. +half across the period */
      v = DAC_MID + ((2 * i - (int32_t)SIGGEN_SAMPLES + 1) * half) /
                        ((int32_t)SIGGEN_SAMPLES - 1);
      break;

    case SIGGEN_HALF: { /* sine for the first half, bottom otherwise */
      int32_t b = s_shape[i];
      if (b < 0) {
        b = 0;
      }
      v = bottom + (b * amp) / SHAPE_Q;
      break;
    }

    case SIGGEN_LORENTZ: { /* one narrow peak per period, centred */
      int32_t dx = i - (int32_t)SIGGEN_SAMPLES / 2;
      int32_t w = (int32_t)SIGGEN_SAMPLES / 8;
      int32_t lv = (w * w * 1024) / (w * w + dx * dx); /* 1024 at the peak */
      v = bottom + (lv * amp) / 1024;
      break;
    }

    case SIGGEN_SINK_PULSE: /* narrow pulse on the bottom rail */
      v = (i < high) ? bottom + amp : bottom;
      break;

    default:
      v = DAC_MID;
      break;
    }

    s_table[i] = (uint16_t)clamp_i32(v, 0, 4095);
  }
}

/*
 * f_out = SIGGEN_TIMER_CLK_HZ / (DIV + 1) / (PR + 1) / SIGGEN_SAMPLES
 * (docs/notes/peripheral-layout.md section 7).  The stock app keeps ARR = 1
 * for f >= 20 Hz; do the same whenever the prescaler fits, otherwise fall
 * back to a large prescaler and a period that keeps the product right.
 */
static void timer_from_hz(uint32_t hz, uint32_t *div, uint32_t *pr)
{
  uint32_t update = hz * SIGGEN_SAMPLES; /* timer updates per second */
  uint32_t total = (SIGGEN_TIMER_CLK_HZ + update / 2u) / update;
  if (total < 2u) {
    total = 2u;
  }

  if ((total & 1u) == 0u && (total / 2u) <= 0x10000u) {
    *div = total / 2u - 1u; /* ARR = 1, like the stock app */
    *pr = 1u;
    return;
  }

  /* Too slow for ARR = 1 (below ~19 Hz): look for an exact divisor pair, so
   * 1 Hz really is 1 Hz instead of 1 % low.  This only runs on request, and
   * only for the low frequencies. */
  uint32_t first = (total + 0xFFFFu - 1u) / 0xFFFFu;
  if (first < 2u) {
    first = 2u;
  }
  for (uint32_t p = first; p <= 0x10000u && p <= total / 2u; p++) {
    if ((total % p) == 0u && (total / p) <= 0x10000u) {
      *pr = p - 1u;
      *div = total / p - 1u;
      return;
    }
  }

  /* No exact pair: approximate with the largest prescaler. */
  uint32_t d = 0xFFFFu;
  uint32_t p = (total + d) / (d + 1u); /* ceil(total / (d + 1)) */
  *div = d;
  *pr = (p > 0u) ? p - 1u : 0u;
}

/* ------------------------------------------------------------------ */
/* Hardware                                                           */
/* ------------------------------------------------------------------ */

/* Program the table, the timer and the DMA channel.  Caller holds s_lock. */
static void hw_program(void)
{
  DMA_Channel_Type *ch = DMA_CH(DMA2_BASE, 3);

  table_build(s_sig.wave, s_sig.mv, s_sig.duty);

  /* No triggers and no transfers while the table and the timer change. */
  TMR6->ctrl1 &= ~1u;
  ch->ctrl = 0;

  timer_from_hz(s_sig.hz, &s_sig.div, &s_sig.pr);

  TMR6->ctrl1 = 0;
  TMR6->ctrl2 = (TMR6->ctrl2 & ~0x70u) | 0x20u; /* MMS = update */
  TMR6->div = s_sig.div;
  TMR6->pr = s_sig.pr;
  /* Overflow DMA request enable (IDEN bit 8).  Without it TMR6 runs but
   * never requests a transfer and the DMA counter never leaves its reload
   * value; TMR4 in scope.c needs the same bit for the capture channel. */
  TMR6->iden |= TMR_IDEN_OVFDEN;
  TMR6->swevt = 1;

  /* DAC1 is hard-wired to DMA2 channel 3, so the flexible request mux must
   * stay disabled.  Enabling it reroutes the channel to the mux source and
   * the DAC requests are never seen (verified on hardware: no request id in
   * 0x00..0xFF moves the counter).  DMA1 C7 in scope.c is the opposite case. */
  DMA_SRC_SEL1(DMA2_BASE) &= ~(1u << 24);
  ch->paddr = (uint32_t)&DAC->d1dth12r;
  ch->maddr = (uint32_t)s_table;
  ch->dtcnt = SIGGEN_SAMPLES;
  DMA_CLR(DMA2_BASE) = 0xF00u;
  ch->ctrl = SIGGEN_DMA2_C3_CTRL;

  /* Keep the output buffer disabled (D1OBDIS) like the stock firmware
   * (FUN_0801B8DC writes 0x1007).  Measured through the scope front end in a
   * loopback, enabling the buffer halves the delivered amplitude (70 counts
   * p-p at 2900 mVpp / range 1 instead of 136): the unbuffered output drives
   * this high-impedance load better than the internal buffer. */
  DAC->ctrl = DAC_CTRL_D1EN | DAC_CTRL_D1OBDIS | DAC_CTRL_D1TRGEN |
              DAC_CTRL_D1DMAEN;

  s_sig.dma = SIGGEN_DMA_UNKNOWN;
  s_sig.start_ms = millis();
  s_sig.sw_idx = 0;
  s_sig.seq++;

  if (s_sig.running) {
    TMR6->ctrl1 |= 1u;
  }
}

/* Clamp the settings so the synthesis and the timer maths stay valid. */
static void settings_clamp(void)
{
  if (s_sig.wave >= SIGGEN_WAVE_COUNT) {
    s_sig.wave = SIGGEN_SINE;
  }
  if (s_sig.hz < SIGGEN_HZ_MIN) {
    s_sig.hz = SIGGEN_HZ_MIN;
  }
  if (s_sig.hz > SIGGEN_HZ_MAX) {
    s_sig.hz = SIGGEN_HZ_MAX;
  }
  if (s_sig.mv > SIGGEN_VREF_MV) {
    s_sig.mv = SIGGEN_VREF_MV;
  }
  if (s_sig.duty < 1u) {
    s_sig.duty = 1u;
  }
  if (s_sig.duty > 99u) {
    s_sig.duty = 99u;
  }
}

int siggen_init(void)
{
  if (s_lock == NULL) {
    s_lock = xSemaphoreCreateMutex();
    if (s_lock == NULL) {
      return -1;
    }
  }

  s_sig.wave = SIGGEN_SINE;
  s_sig.hz = SIGGEN_DEFAULT_HZ;
  s_sig.mv = SIGGEN_DEFAULT_MV;
  s_sig.duty = SIGGEN_DEFAULT_DUTY;
  s_sig.running = 0;
  s_sig.dma = SIGGEN_DMA_UNKNOWN;
  s_sig.seq = 0;

  shape_init();

  CRM_APB2EN |= CRM_APB2EN_GPIOA;
  CRM_AHBEN |= CRM_AHBEN_DMA2;
  CRM_APB1EN |= CRM_APB1EN_TMR6 | CRM_APB1EN_DAC;

  /* PA4 = DAC1_OUT, analog. */
  gpio_config(GPIOA, 1u << 4, GPIO_CFG_ANALOG);

  DAC->ctrl = 0;
  DAC->d1dth12r = DAC_MID;

  DMA_SRC_SEL1(DMA2_BASE) &= ~(1u << 24);
  DMA_CLR(DMA2_BASE) = 0xF00u;

  /* The hardware is only programmed and started by siggen_start(), i.e. from a
   * console command or the test page's loop test.  Bring-up just leaves the
   * DAC idle, so a fault in the generator path cannot take USB enumeration
   * down with it before the console is up - and PA4 stays silent until the
   * user asks for an output. */
  settings_clamp();
  s_sig.running = 0;
  s_sig.dma = SIGGEN_DMA_OFF;
  s_sig.div = 0;
  s_sig.pr = 0;
  return 0;
}

void siggen_start(void)
{
  if (s_lock == NULL) {
    return;
  }
  siggen_lock();
  s_sig.running = 1;
  hw_program();
  siggen_unlock();
}

void siggen_stop(void)
{
  if (s_lock == NULL) {
    return;
  }
  siggen_lock();
  s_sig.running = 0;
  TMR6->ctrl1 &= ~1u;
  DMA_CH(DMA2_BASE, 3)->ctrl = 0;
  DAC->ctrl = 0;
  s_sig.dma = SIGGEN_DMA_OFF;
  siggen_unlock();
}

/* Store a new setting, clamp it and re-program running hardware. */
static void settings_update(void)
{
  settings_clamp();
  if (s_sig.running) {
    hw_program();
  }
}

void siggen_set_wave(siggen_wave_t wave)
{
  if (s_lock == NULL) {
    return;
  }
  siggen_lock();
  s_sig.wave = wave;
  settings_update();
  siggen_unlock();
}

void siggen_set_frequency(uint32_t hz)
{
  if (s_lock == NULL) {
    return;
  }
  siggen_lock();
  s_sig.hz = hz;
  settings_update();
  siggen_unlock();
}

void siggen_set_amplitude(uint32_t mv)
{
  if (s_lock == NULL) {
    return;
  }
  siggen_lock();
  s_sig.mv = mv;
  settings_update();
  siggen_unlock();
}

void siggen_set_duty(uint32_t duty)
{
  if (s_lock == NULL) {
    return;
  }
  siggen_lock();
  s_sig.duty = duty;
  settings_update();
  siggen_unlock();
}

void siggen_snapshot(siggen_state_t *out)
{
  if (out == NULL) {
    return;
  }
  siggen_lock();
  out->wave = s_sig.wave;
  out->hz = s_sig.hz;
  out->mv = s_sig.mv;
  out->duty = s_sig.duty;
  out->running = s_sig.running;
  out->dma = s_sig.dma;
  out->div = s_sig.div;
  out->pr = s_sig.pr;
  out->seq = s_sig.seq;
  siggen_unlock();
}

/* ------------------------------------------------------------------ */
/* Runtime supervision (manager task)                                 */
/* ------------------------------------------------------------------ */

/*
 * Is the circular DMA actually moving samples?  The old house task only
 * checked "the counter never left its reload value", which misses a channel
 * that moved once and then stalled, so require movement: either the counter
 * changes across a window wide enough for the slowest useful setting (1 Hz =
 * 100 updates/s), or the full-transfer flag of a completed table loop is set.
 * Delays ~25 ms, so call it without the lock.
 */
static int dma_alive(void)
{
  DMA_Channel_Type *ch = DMA_CH(DMA2_BASE, 3);

  DMA_CLR(DMA2_BASE) = (1u << 8) | (1u << 9) | (1u << 10); /* generic/FDT/HDT */
  uint32_t first = ch->dtcnt & 0xFFFFu;
  delay_ms(25);
  uint32_t second = ch->dtcnt & 0xFFFFu;

  if (DMA_STS(DMA2_BASE) & (1u << 9)) { /* one full 100-sample loop */
    DMA_CLR(DMA2_BASE) = (1u << 9);
    return 1;
  }
  return first != second;
}

/* Software fallback: write the next table entry by hand and trigger a
 * conversion.  Only used when the DMA path is dead; the manager task calls
 * this once per poll, which is what the old house task did. */
static void software_step(void)
{
  DAC->d1dth12r = s_table[s_sig.sw_idx % SIGGEN_SAMPLES];
  DAC->swtrg = 1u;
  s_sig.sw_idx++;
}

int siggen_poll(uint32_t now_ms)
{
  int state;

  if (s_lock == NULL) {
    return SIGGEN_DMA_UNKNOWN;
  }

  siggen_lock();
  int running = s_sig.running;
  int dma = s_sig.dma;
  uint32_t started = s_sig.start_ms;
  uint32_t seq = s_sig.seq;
  int due = running && dma == SIGGEN_DMA_UNKNOWN &&
            ((now_ms - started) >= 100u);
  siggen_unlock();

  if (!running) {
    /* Stopped on purpose: nothing to supervise, and the caller must not read
     * this as "still deciding" (that is what the grace period means). */
    return SIGGEN_DMA_OFF;
  }

  if (dma == SIGGEN_DMA_UNKNOWN) {
    if (!due) {
      return SIGGEN_DMA_UNKNOWN;
    }
    /* Grace period is over: decide once.  Freshly programmed hardware can
     * take a moment to produce the first request, hence the grace period. */
    state = dma_alive() ? SIGGEN_DMA_RUNNING : SIGGEN_DMA_SOFTWARE;

    siggen_lock();
    if (s_sig.seq != seq) {
      /* The generator was re-programmed while we probed (console command):
       * the result belongs to the old configuration, so start over. */
      siggen_unlock();
      return SIGGEN_DMA_UNKNOWN;
    }
    if (!state) {
      /* Stop the timer and switch the DAC to direct writes, exactly like the
       * former house-task fallback. */
      TMR6->ctrl1 &= ~1u;
      DAC->ctrl = DAC_CTRL_D1EN | DAC_CTRL_D1OBDIS;
    }
    s_sig.dma = state;
    siggen_unlock();
    return state;
  }

  if (dma == SIGGEN_DMA_SOFTWARE) {
    siggen_lock();
    software_step();
    siggen_unlock();
  }
  return dma;
}

/* ------------------------------------------------------------------ */
/* Console diagnostics                                                */
/* ------------------------------------------------------------------ */

void siggen_debug_dump(void)
{
  DMA_Channel_Type *ch = DMA_CH(DMA2_BASE, 3);

  /* The dump needs the path programmed, but the output is off by default:
   * remember whether it was running and restore that at the end. */
  siggen_state_t prev;
  siggen_snapshot(&prev);

  siggen_start(); /* make sure the path is programmed, like cmd_dacdbg did */
  delay_ms(20);

  uint32_t ctrl1 = TMR6->ctrl1, ctrl2 = TMR6->ctrl2, iden = TMR6->iden;
  uint32_t div = TMR6->div, pr = TMR6->pr;
  uint32_t cval_a = TMR6->cval;
  uint32_t dacctrl = DAC->ctrl;
  uint32_t c3 = ch->ctrl, dt_a = ch->dtcnt;
  uint32_t pa = ch->paddr, ma = ch->maddr;
  uint32_t sts = DMA_STS(DMA2_BASE);
  uint32_t sel0 = DMA_SRC_SEL0(DMA2_BASE), sel1 = DMA_SRC_SEL1(DMA2_BASE);

  delay_ms(5);
  uint32_t cval_b = TMR6->cval, dt_b = ch->dtcnt;
  delay_ms(5);
  uint32_t cval_c = TMR6->cval, dt_c = ch->dtcnt;

  uart_printf("tmr6 ctrl1=%08lX ctrl2=%08lX iden=%08lX div=%lu pr=%lu\r\n",
              (unsigned long)ctrl1, (unsigned long)ctrl2,
              (unsigned long)iden, (unsigned long)div, (unsigned long)pr);
  uart_printf("tmr6 cval=%lu %lu %lu (should count up)\r\n",
              (unsigned long)cval_a, (unsigned long)cval_b,
              (unsigned long)cval_c);
  uart_printf("dac  ctrl=%08lX (want D1EN|TRGEN|DMAEN)\r\n",
              (unsigned long)dacctrl);
  uart_printf("dma2 c3ctrl=%08lX dtcnt=%lu %lu %lu\r\n",
              (unsigned long)c3, (unsigned long)dt_a, (unsigned long)dt_b,
              (unsigned long)dt_c);
  uart_printf("dma2 c3paddr=%08lX c3maddr=%08lX\r\n",
              (unsigned long)pa, (unsigned long)ma);
  uart_printf("dma2 sts=%08lX sel0=%08lX sel1=%08lX\r\n",
              (unsigned long)sts, (unsigned long)sel0, (unsigned long)sel1);

  if (!prev.running) {
    siggen_stop(); /* the generator was silent: leave it that way */
  }
}

void siggen_rate_test(void)
{
  DMA_Channel_Type *ch = DMA_CH(DMA2_BASE, 3);

  siggen_state_t prev;
  siggen_snapshot(&prev);

  siggen_start();
  delay_ms(5);

  /* One-shot 64K transfer: time how long the DAC requests take. */
  ch->ctrl = 0;
  ch->dtcnt = 0xFFFFu;
  ch->ctrl = SIGGEN_DMA2_C3_ONE_SHOT;
  uint32_t t0 = millis();
  while ((ch->dtcnt & 0xFFFFu) != 0u) {
    if ((millis() - t0) > 3000u) {
      break;
    }
  }
  uint32_t elapsed = millis() - t0;
  uint32_t done = 0xFFFFu - (ch->dtcnt & 0xFFFFu);

  siggen_start(); /* back to the circular SIGGEN_SAMPLES configuration */

  uart_printf("dacrate: %lu transfers in %lu ms -> %lu Hz request rate\r\n",
              (unsigned long)done, (unsigned long)elapsed,
              (unsigned long)(elapsed ? (done * 1000u / elapsed) : 0u));

  if (!prev.running) {
    siggen_stop(); /* the generator was silent: leave it that way */
  }
}

int siggen_selftest(void)
{
  siggen_state_t prev;
  siggen_snapshot(&prev);

  /* Start from a known configuration so the check also covers hw_program()
   * (table, timer dividers, DMA channel), not just a running timer. */
  siggen_start();
  delay_ms(20);

  int alive = dma_alive();

  if (prev.running) {
    siggen_start(); /* re-apply the previous configuration */
  } else {
    siggen_stop();
  }
  return alive;
}

/* ------------------------------------------------------------------ */
/* Wave names                                                         */
/* ------------------------------------------------------------------ */

const char *siggen_wave_name(siggen_wave_t wave)
{
  static const char *const names[SIGGEN_WAVE_COUNT] = {
      "sine", "square", "full", "revstep",
      "saw",  "half",   "lorentz", "sink",
  };

  if ((unsigned)wave >= SIGGEN_WAVE_COUNT) {
    return "?";
  }
  return names[wave];
}

int siggen_wave_from_name(const char *name, siggen_wave_t *out)
{
  static const struct {
    const char *name;
    siggen_wave_t wave;
  } alias[] = {
      {"sine", SIGGEN_SINE},        {"sin", SIGGEN_SINE},
      {"square", SIGGEN_SQUARE},    {"sqr", SIGGEN_SQUARE},
      {"full", SIGGEN_FULL},        {"fullwave", SIGGEN_FULL},
      {"revstep", SIGGEN_REV_STEP}, {"reverse-step", SIGGEN_REV_STEP},
      {"step", SIGGEN_REV_STEP},    {"saw", SIGGEN_SAWTOOTH},
      {"sawtooth", SIGGEN_SAWTOOTH}, {"half", SIGGEN_HALF},
      {"halfwave", SIGGEN_HALF},    {"lorentz", SIGGEN_LORENTZ},
      {"sink", SIGGEN_SINK_PULSE},  {"sinkpulse", SIGGEN_SINK_PULSE},
      {"pulse", SIGGEN_SINK_PULSE},
  };

  if (name == NULL || out == NULL) {
    return 0;
  }
  for (unsigned i = 0; i < sizeof(alias) / sizeof(alias[0]); i++) {
    if (strcmp(alias[i].name, name) == 0) {
      *out = alias[i].wave;
      return 1;
    }
  }
  return 0;
}
