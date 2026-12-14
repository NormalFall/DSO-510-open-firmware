/*
 * Signal generator (board/library layer).
 *
 * The generator is the stock "Signal Generator": TMR6 update events clock
 * DAC1 out on PA4 through DMA2 channel 3, walking a 100-entry table.  The
 * stock app computes the timer prescaler from the requested frequency
 * (`FUN_0801B80C`) and configures DAC/DMA2 C3/PA4 (`FUN_0801B8DC`);
 * `docs/notes/peripheral-layout.md` has the recovered register values.
 *
 * The waveforms are the ones the stock UI offers (`Sine Wave`, `Square Wave`,
 * `Full Wave`, `Reverse Step Wave`, `Sawtooth wave`, `Half-wave`, `Lorentz
 * waves`, `Sink Pulse`), synthesised into the same 100-entry table.  Only the
 * table, the timer divider and the amplitude/duty scaling change - the
 * TMR6 -> DMA2 C3 -> DAC1 path is always the same.
 *
 * Ownership:
 *   - this module owns DAC1, TMR6 and DMA2 channel 3 (like `scope.c` owns
 *     TMR4/DMA1 for the capture side);
 *   - the generator needs an RTOS task to be *used*: the manager task calls
 *     siggen_poll() every 20 ms, which verifies that the DMA is actually
 *     moving samples and falls back to stepping the DAC from software when it
 *     is not (that is the only way the output survives a broken DMA);
 *   - configuration calls are safe from any task; the module takes its own
 *     mutex, never the ui lock, and never blocks while holding it;
 *   - siggen_debug_dump()/siggen_rate_test() print, so call them from the
 *     console task only.
 */

#ifndef DSO510_SIGGEN_H
#define DSO510_SIGGEN_H

#include <stdint.h>

/* 100 samples per period, exactly like the stock table at 0x200002EA. */
#define SIGGEN_SAMPLES   100u
/* DAC reference (VDDA) and the resulting 0..SIGGEN_VREF_MV output window. */
#define SIGGEN_VREF_MV   3300u
#define SIGGEN_HZ_MIN    1u
#define SIGGEN_HZ_MAX    100000u

/* Defaults: the 1 kHz sine the firmware has always produced on PA4. */
#define SIGGEN_DEFAULT_HZ   1000u
#define SIGGEN_DEFAULT_MV   2900u
#define SIGGEN_DEFAULT_DUTY 50u

/* Waveforms, in the order of the stock menu strings. */
typedef enum {
  SIGGEN_SINE = 0,     /* Sine Wave */
  SIGGEN_SQUARE,       /* Square Wave, duty-controlled */
  SIGGEN_FULL,         /* Full Wave (full-wave rectified sine) */
  SIGGEN_REV_STEP,     /* Reverse Step Wave (descending staircase) */
  SIGGEN_SAWTOOTH,     /* Sawtooth wave */
  SIGGEN_HALF,         /* Half-wave (half-wave rectified sine) */
  SIGGEN_LORENTZ,      /* Lorentz waves (one narrow peak per period) */
  SIGGEN_SINK_PULSE,   /* Sink Pulse (narrow pulse, duty-controlled width) */
  SIGGEN_WAVE_COUNT
} siggen_wave_t;

/* siggen_poll() result: is the DMA path actually moving samples? */
#define SIGGEN_DMA_OFF      (-2) /* output stopped, nothing to supervise */
#define SIGGEN_DMA_UNKNOWN  (-1) /* not determined yet (grace period) */
#define SIGGEN_DMA_SOFTWARE (0)  /* falling back to software DAC writes */
#define SIGGEN_DMA_RUNNING  (1)  /* DMA2 C3 is driving the DAC */

/* Snapshot of the generator.  The settings are what was requested; `dma` says
 * how the output is actually being produced. */
typedef struct {
  siggen_wave_t wave;
  uint32_t hz;      /* output frequency (0 would have been clamped to 1) */
  uint32_t mv;      /* peak-to-peak amplitude, 0..SIGGEN_VREF_MV */
  uint32_t duty;    /* percent, 1..99 (square / sink pulse) */
  int running;      /* TMR6 enabled */
  int dma;          /* SIGGEN_DMA_* */
  uint32_t div;     /* applied TMR6 prescaler */
  uint32_t pr;      /* applied TMR6 period */
  uint32_t seq;     /* bumped on every applied configuration */
} siggen_state_t;

/* Clocks, PA4, DAC1, TMR6 and DMA2 C3.  Creates the lock, synthesises the
 * default 1 kHz sine and loads it **without starting the timer**: the output
 * stays off until siggen_start() (a `siggen`/`sine on` command) or the test
 * page's loop test asks for it.  0 = ok. */
int siggen_init(void);

/* Start / stop the output.  Both re-apply the current settings, so a start
 * after a stop restores the table, the timer and the DMA channel. */
void siggen_start(void);
void siggen_stop(void);

/* Configuration.  Safe from any task; applied immediately when running (the
 * manager task only supervises the DMA and the software fallback afterwards).
 * Values are clamped: hz to SIGGEN_HZ_MIN..SIGGEN_HZ_MAX, mv to
 * 0..SIGGEN_VREF_MV, duty to 1..99. */
void siggen_set_wave(siggen_wave_t wave);
void siggen_set_frequency(uint32_t hz);
void siggen_set_amplitude(uint32_t mv);
void siggen_set_duty(uint32_t duty);

/* Copy the current settings + applied hardware state. */
void siggen_snapshot(siggen_state_t *out);

/* Manager task only: verify the DMA path and keep the output alive.
 * Returns SIGGEN_DMA_OFF while the output is stopped, SIGGEN_DMA_UNKNOWN
 * during the 100 ms grace period after (re)programming, otherwise
 * SIGGEN_DMA_RUNNING or SIGGEN_DMA_SOFTWARE.  Does not print and does not
 * take the ui lock. */
int siggen_poll(uint32_t now_ms);

/* One-shot path check for `selftest`: starts the generator if it is stopped,
 * waits for the DMA to move samples, then restores the previous on/off state.
 * Returns 1 when DMA2 C3 really moved samples.  Console task only (it waits). */
int siggen_selftest(void);

/* Console diagnostics (they print): register dump and DMA request rate. */
void siggen_debug_dump(void);
void siggen_rate_test(void);

/* Wave names as printed by the GUI/console ("sine", "square", ...). */
const char *siggen_wave_name(siggen_wave_t wave);
/* Parse a console wave name (accepts the aliases listed here).  1 = ok. */
int siggen_wave_from_name(const char *name, siggen_wave_t *out);

#endif /* DSO510_SIGGEN_H */
