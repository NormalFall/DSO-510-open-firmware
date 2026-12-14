/*
 * DSO-510 oscilloscope front end.
 *
 * Recovered path:
 *   - external ADC data bus: PB0..PB7 (input floating)
 *   - ADC sample clock:      PB8 = TMR4_CH3 (AF push-pull, 50% PWM)
 *   - trigger input:         PA0 = EXINT0 (optional)
 *   - capture DMA:           DMA1 channel 7, 8-bit, GPIOB.IDT -> memory
 *   - DMA request:           TMR4 overflow (flexible request id 0x4F)
 *   - input coupling:        PC5 (low = AC, high = DC), see below
 *
 * This is a free-running capture.  Triggering is done in software on the
 * captured buffer; the stock app's EXINT0/TMR12 hardware trigger path can be
 * added later without changing the API (the stock image contains that handler
 * but never arms the line - see docs/notes/trigger.md).
 */

#include "regs.h"
#include "dso510.h"

#define SCOPE_TIMER_HZ 240000000u
#define DMA1_C7_FULL_FLAG (1u << 25)

static uint32_t g_scope_rate;

static void scope_calc_div_pr(uint32_t rate, uint32_t *div, uint32_t *pr)
{
  if (rate == 0u) {
    rate = 100000u;
  }

  uint32_t total = SCOPE_TIMER_HZ / rate;
  if (total == 0u) {
    total = 1u;
  }

  uint32_t d = 0u;
  while ((total / (d + 1u)) > 65536u && d < 65535u) {
    d++;
  }
  uint32_t p = total / (d + 1u);
  if (p == 0u) {
    p = 1u;
  }

  *div = d;
  *pr = p - 1u;
}

int dso510_scope_init(void)
{
  CRM_APB2EN |= CRM_APB2EN_GPIOA | CRM_APB2EN_GPIOB;
  CRM_AHBEN |= CRM_AHBEN_DMA1;
  CRM_APB1EN |= (1u << 2); /* TMR4 */

  /* PB0..PB7 = external ADC data bus, input floating. */
  gpio_config(GPIOB, 0x00FFu, GPIO_CFG_IN_FLOAT);

  /* PB8 = TMR4_CH3 sample clock output. */
  gpio_config(GPIOB, 1u << 8, GPIO_CFG_AF_PP);

  /* PA0 = EXINT0 trigger input (not used by the software trigger yet). */
  gpio_config(GPIOA, 1u << 0, GPIO_CFG_IN_FLOAT);

  /* Keep TMR4 stopped until a capture starts. */
  TMR4->ctrl1 = 0;
  DMA_CH(DMA1_BASE, 7)->ctrl = 0;

  /* AC is the factory setting; do not inherit the stock settings page. */
  dso510_scope_set_coupling(DSO510_COUPLING_AC);
  return 0;
}

/* ------------------------------------------------------------------ */
/* Input coupling: AC / DC (PC5)                                      */
/* ------------------------------------------------------------------ */
/* The stock app's `Coupling: AC/DC` item drives PC5: low = AC (the factory
 * setting), high = DC.  The stock boot code configures PC5 as a push-pull
 * output (`main` @ 0x802a5be); measured on hardware, the input pull that the
 * custom range pins use is too weak to move the coupling switch, so this
 * function drives it push-pull as well (DAC square 1 kHz / 20 % / 2900 mVpp
 * looped into the probe at range 1: AC reads min 100, mean 130, max 242
 * counts, DC shifts the whole waveform up to min 136, mean 162, clipping at
 * 255).  The stock app also saved the choice in the settings page at
 * 0x08006001, but the custom firmware always starts in AC instead, because the
 * probe calibration and the test page measure an AC-coupled baseline.  PC5 is
 * owned by this module: do not drive it anywhere else. */
static dso510_coupling_t g_coupling = DSO510_COUPLING_AC;

void dso510_scope_set_coupling(dso510_coupling_t coupling)
{
  CRM_APB2EN |= CRM_APB2EN_GPIOC;

  /* The stock boot code configures PC5 as a push-pull output; an input pull
   * is not enough to drive the coupling switch. */
  gpio_config(GPIOC, 1u << 5, GPIO_CFG_OUT_PP);

  if (coupling == DSO510_COUPLING_DC) {
    gpio_set(GPIOC, 1u << 5); /* high: DC */
    g_coupling = DSO510_COUPLING_DC;
  } else {
    gpio_clear(GPIOC, 1u << 5); /* low: AC */
    g_coupling = DSO510_COUPLING_AC;
  }
}

dso510_coupling_t dso510_scope_coupling(void)
{
  return g_coupling;
}

const char *dso510_scope_coupling_name(dso510_coupling_t coupling)
{
  return coupling == DSO510_COUPLING_DC ? "DC" : "AC";
}

/* The external ADC needs its sample clock to be running before it produces
 * valid data.  Measured on hardware: whenever the clock has been stopped for
 * more than a few milliseconds, the 5th and 6th sample clock after the restart
 * come back as garbage codes (96, 98, 116, 219 ... depending on how long the
 * converter was idle) and the 4 before them are the previous run's last
 * conversions, so a capture armed together with the clock starts with up to
 * six wrong samples.  Eight clocks are enough to flush it; keep a margin. */
#define SCOPE_WARMUP_CLOCKS 16u

static void scope_program_timer(uint32_t div, uint32_t pr)
{
  /* TMR4: update event = sample clock; CH3 = 50% clock on PB8. */
  TMR4->ctrl2 = (TMR4->ctrl2 & ~0x70u) | 0x20u; /* MMS = update */
  TMR4->div = div;
  TMR4->pr = pr;
  TMR4->c3dt = (pr + 1u) / 2u;
  TMR4->cm2 = (TMR4->cm2 & ~0x70u) | 0x60u; /* CH3 PWM mode 1 */
  TMR4->cctrl |= 0x300u;                    /* CH3 enable + polarity */
  TMR4->iden |= TMR_IDEN_OVFDEN;            /* overflow DMA request */
  TMR4->brk |= 0x8000u;                     /* output enable */
  TMR4->stctrl |= 0x80u;
}

/* Wait for `n` update events.  The counter is watched rather than the ISTS
 * overflow flag: ISTS is clear-by-writing-0, which is easy to get wrong, while
 * a wrap of CVAL is unambiguous. */
static void scope_wait_overflows(uint32_t n)
{
  uint32_t last = TMR4->cval;
  uint32_t guard = 20000000u;

  while (n != 0u) {
    uint32_t now = TMR4->cval;
    if (now < last) {
      n--;
    }
    last = now;
    if (guard-- == 0u) {
      break;
    }
  }
}

int dso510_scope_capture(uint8_t *buf, uint32_t count, uint32_t sample_rate)
{
  if (buf == 0 || count == 0u) {
    return -1;
  }
  if (count > 65535u) {
    count = 65535u;
  }

  uint32_t div, pr;
  scope_calc_div_pr(sample_rate, &div, &pr);
  g_scope_rate = SCOPE_TIMER_HZ / ((div + 1u) * (pr + 1u));

  DMA_Channel_Type *ch = DMA_CH(DMA1_BASE, 7);

  /* Stop everything before reprogramming. */
  TMR4->ctrl1 = 0;
  ch->ctrl = 0;
  DMA_CLR(DMA1_BASE) = (0xFu << 24);

  /* 1. Start the sample clock and let the external ADC settle: arming the DMA
   *    together with the clock would capture the converter's wake-up codes. */
  scope_program_timer(div, pr);
  TMR4->swevt = 1u; /* load the dividers written above */
  TMR4->ctrl1 = 1u;
  scope_wait_overflows(SCOPE_WARMUP_CLOCKS);

  /* 2. Now arm the channel: 8-bit, peripheral -> memory, memory increment,
   *    high priority, enable.  The timer keeps its own (already settled)
   *    cadence, so this changes nothing about the sample clock. */
  ch->dtcnt = count;
  ch->paddr = (uint32_t)&GPIOB->idt;
  ch->maddr = (uint32_t)buf;

  /* Channel 7 flexible request = TMR4 overflow (0x4F). */
  DMA_SRC_SEL1(DMA1_BASE) =
      (DMA_SRC_SEL1(DMA1_BASE) & ~(0xFFu << 16)) | (0x4Fu << 16);
  DMA_SRC_SEL1(DMA1_BASE) |= (1u << 24); /* flexible mode */

  DMA_CLR(DMA1_BASE) = (0xFu << 24); /* no stale full flag from earlier runs */
  ch->ctrl = 0x3081u;

  uint32_t timeout = 50000000u;
  while ((DMA_STS(DMA1_BASE) & DMA1_C7_FULL_FLAG) == 0u) {
    if (timeout-- == 0u) {
      break;
    }
  }

  uint32_t ok = (DMA_STS(DMA1_BASE) & DMA1_C7_FULL_FLAG) ? 1u : 0u;

  TMR4->ctrl1 = 0u;
  ch->ctrl = 0u;
  DMA_CLR(DMA1_BASE) = (0xFu << 24);

  return ok ? 0 : -1;
}

uint32_t dso510_scope_last_rate(void)
{
  return g_scope_rate;
}

uint32_t dso510_scope_find_trigger(const int16_t *buf, uint32_t count,
                                   int16_t level, dso510_trigger_edge_t edge)
{
  if (buf == 0 || count < 2u) {
    return 0u;
  }

  for (uint32_t i = 1u; i < count; i++) {
    if (edge == DSO510_TRIG_RISING) {
      if (buf[i - 1u] < level && buf[i] >= level) {
        return i;
      }
    } else {
      if (buf[i - 1u] > level && buf[i] <= level) {
        return i;
      }
    }
  }
  return 0u;
}

void dso510_scope_print_csv(const int16_t *buf, uint32_t count,
                            uint32_t sample_rate, int mv)
{
  if (buf == 0 || count == 0u) {
    return;
  }

  int16_t min = buf[0];
  int16_t max = buf[0];
  for (uint32_t i = 1; i < count; i++) {
    if (buf[i] < min) min = buf[i];
    if (buf[i] > max) max = buf[i];
  }

  uart_printf("# scope count=%lu rate=%luHz min=%d max=%d unit=%s\r\n",
              (unsigned long)count, (unsigned long)sample_rate, min, max,
              mv ? "mV" : "counts");
  uart_printf("index,%s\r\n", mv ? "mv" : "counts");
  for (uint32_t i = 0; i < count; i++) {
    uart_printf("%lu,%d\r\n", (unsigned long)i, buf[i]);
  }
}
