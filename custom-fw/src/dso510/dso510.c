/*
 * DSO-510 custom firmware - board support.
 *
 * Everything here is derived from the recovered DSO-510 application layout:
 *   - 8 MHz HEXT -> PLL 240 MHz, AHB 240, APB1/APB2 120
 *   - USART1 TX on PA9
 *   - W25Q64 on SPI3 (PC10/11/12, CS=PD12)
 *   - ST7789-class LCD on XMC bank1 (cmd 0x6001FFFE, data 0x60020000)
 *   - 9 keys on PB13/14/15, PC6/7/8/9, PD2/PD13
 *   - DAC1 on PA4, triggered by TMR6 and fed by DMA2 channel 3
 *   - charger detect on PA8
 *   - battery divider on PC3 (ADC1 channel 13)
 */

#include "regs.h"
#include "dso510.h"
#include "usb_serial.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define SYSTEM_CLOCK_HZ 240000000u
#define APB1_CLOCK_HZ   120000000u
#define APB2_CLOCK_HZ   120000000u

/* Convenience initialiser for the whole board. */
void dso510_init(uint32_t uart_baud)
{
  clock_init();
  systick_init();
  uart1_init(uart_baud);
  spi3_init();
  keys_init();
  backlight_init();
  (void)lcd_init();
  dac_init();
  dac_start();
  frontend_init();
  (void)dso510_scope_init();
  (void)battery_init();
}

/* ------------------------------------------------------------------ */
/* Clock tree: HEXT 8 MHz -> PLL 240 MHz                              */
/* ------------------------------------------------------------------ */
void clock_init(void)
{
  /* Run from HICK while we reconfigure the PLL. */
  CRM_CTRL |= CRM_CTRL_HICKEN;
  while (!(CRM_CTRL & CRM_CTRL_HICKSTBL)) {
  }
  CRM_CFG &= ~CRM_CFG_SCLKSEL_MASK;
  while ((CRM_CFG & CRM_CFG_SCLKSTS_MASK) != 0) {
  }

  /* Reset PLL / HEXT / clock-failure detector. */
  CRM_CTRL &= ~(CRM_CTRL_PLLEN | CRM_CTRL_HEXTEN | CRM_CTRL_CFDEN);
  CRM_CFG = 0;
  CRM_MISC1 = 0;
  CRM_CLKINT = 0x009F0000u;

  /* Enable the 8 MHz crystal. */
  CRM_CTRL |= CRM_CTRL_HEXTEN;
  while (!(CRM_CTRL & CRM_CTRL_HEXTSTBL)) {
  }

  /* PLL: HEXT/2 * 60 = 240 MHz, range > 72 MHz.
   * The CRM encodes multiplier 60 as 59 (0x3B): low nibble 11, high 2 bits 3. */
  uint32_t cfg = CRM_CFG;
  cfg |= CRM_CFG_PLLRCS | CRM_CFG_PLLHEXTDIV;
  cfg &= ~(0xFu << 18);
  cfg |= (11u << 18);
  cfg &= ~(3u << 29);
  cfg |= (3u << 29);
  cfg |= CRM_CFG_PLLRANGE;
  CRM_CFG = cfg;

  CRM_CTRL |= CRM_CTRL_PLLEN;
  while (!(CRM_CTRL & CRM_CTRL_PLLSTBL)) {
  }

  /* AHB /1, APB1 /2, APB2 /2. */
  cfg = CRM_CFG;
  cfg &= ~(0xFu << 4);
  cfg &= ~(7u << 8);
  cfg |= (4u << 8);
  cfg &= ~(7u << 11);
  cfg |= (4u << 11);
  CRM_CFG = cfg;

  /* Auto-step switch to PLL. */
  CRM_MISC3 |= (3u << 4);
  CRM_CFG = (CRM_CFG & ~CRM_CFG_SCLKSEL_MASK) | 2u;
  while ((CRM_CFG & CRM_CFG_SCLKSTS_MASK) != (2u << 2)) {
  }
  CRM_MISC3 &= ~(3u << 4);

  /* HEXT divider field is unused here; use HICK 48 MHz for USB. */
  CRM_MISC3 &= ~(3u << 12);
  CRM_MISC3 |= (1u << 8);
}

/* ------------------------------------------------------------------ */
/* GPIO helpers                                                       */
/* ------------------------------------------------------------------ */
void gpio_config(void *port, uint16_t pins, uint8_t cfg_nibble)
{
  GPIO_Type *g = (GPIO_Type *)port;
  uint32_t cfglr = g->cfglr;
  uint32_t cfghr = g->cfghr;

  for (int i = 0; i < 8; i++) {
    if (pins & (1u << i)) {
      cfglr = (cfglr & ~(0xFu << (i * 4))) | ((uint32_t)cfg_nibble << (i * 4));
    }
  }
  for (int i = 8; i < 16; i++) {
    if (pins & (1u << i)) {
      cfghr = (cfghr & ~(0xFu << ((i - 8) * 4))) |
              ((uint32_t)cfg_nibble << ((i - 8) * 4));
    }
  }
  g->cfglr = cfglr;
  g->cfghr = cfghr;
}

void gpio_set(void *port, uint16_t pins)
{
  ((GPIO_Type *)port)->scr = pins;
}

void gpio_clear(void *port, uint16_t pins)
{
  ((GPIO_Type *)port)->clr = pins;
}

void gpio_lock(void *port, uint16_t pins)
{
  GPIO_Type *gpio = (GPIO_Type *)port;
  uint32_t temp = 0x00010000u | (uint32_t)pins;

  /* AT32 GPIO write-protect sequence: set WPEN + WPSEQ, clear, set again. */
  gpio->wpr = temp;
  gpio->wpr = (uint32_t)pins;
  gpio->wpr = temp;
  (void)gpio->wpr;
  (void)gpio->wpr;
}

/* ------------------------------------------------------------------ */
/* USART1 debug console (PA9 TX)                                      */
/* ------------------------------------------------------------------ */
#define RX_BUF_SIZE 128
static volatile uint8_t rx_buf[RX_BUF_SIZE];
static volatile uint16_t rx_head;
static volatile uint16_t rx_tail;

void USART1_IRQHandler(void)
{
  uint32_t sts = USART1->sts;
  if (sts & USART_STS_RDBF) {
    uint8_t c = (uint8_t)USART1->dt;
    uint16_t next = (uint16_t)((rx_head + 1u) % RX_BUF_SIZE);
    if (next != rx_tail) {
      rx_buf[rx_head] = c;
      rx_head = next;
    }
  }
}

void uart1_init(uint32_t baud)
{
  CRM_APB2EN |= CRM_APB2EN_GPIOA | CRM_APB2EN_USART1;

  /* PA9 = USART1_TX, AF push-pull.  PA10 = USART1_RX, pull-up input. */
  gpio_config(GPIOA, 1u << 9, GPIO_CFG_AF_PP);
  gpio_config(GPIOA, 1u << 10, GPIO_CFG_IN_PULL);
  gpio_set(GPIOA, 1u << 10);

  USART1->baudr = (APB2_CLOCK_HZ + baud / 2u) / baud;
  USART1->ctrl1 = USART_CTRL1_UEN | USART_CTRL1_TE | USART_CTRL1_RE |
                  USART_CTRL1_RDBFIEN;
  USART1->ctrl2 = 0;
  USART1->ctrl3 = 0;

  /* USART1 is IRQ 37 -> NVIC ISER1 bit 5. */
  NVIC_ISER1 = (1u << 5);
}

int uart_getc(void)
{
  if (rx_head != rx_tail) {
    int c = rx_buf[rx_tail];
    rx_tail = (uint16_t)((rx_tail + 1u) % RX_BUF_SIZE);
    return c;
  }
  return usb_serial_getc();
}

void uart_putc(char c)
{
  while (!(USART1->sts & USART_STS_TDBE)) {
  }
  USART1->dt = (uint8_t)c;
  usb_serial_putc(c);
}

void uart_puts(const char *s)
{
  while (*s) {
    if (*s == '\n') {
      uart_putc('\r');
    }
    uart_putc(*s++);
  }
}

void uart_printf(const char *fmt, ...)
{
  char buf[256];
  va_list ap;
  va_start(ap, fmt);
  int n = vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  if (n < 0) {
    return;
  }
  if ((size_t)n >= sizeof(buf)) {
    n = sizeof(buf) - 1;
  }
  for (int i = 0; i < n; i++) {
    uart_putc(buf[i]);
  }
}

/* ------------------------------------------------------------------ */
/* SPI3 / W25Q64                                                      */
/* ------------------------------------------------------------------ */
void spi3_init(void)
{
  CRM_APB2EN |= CRM_APB2EN_IOMUX | CRM_APB2EN_GPIOC | CRM_APB2EN_GPIOD;
  CRM_APB1EN |= CRM_APB1EN_SPI3;

  /* The stock SPI3 init remaps SPI3 to PC10/11/12 via IOMUX register
   * 0x40010028 bits 24:25 = 3.  Without this the W25Q64 is not connected. */
  volatile uint32_t *iomux = (volatile uint32_t *)0x40010000u;
  iomux[0x28u / 4u] = (iomux[0x28u / 4u] & ~(3u << 24)) | (3u << 24);

  /* SPI3 on PC10/11/12, AF push-pull. */
  gpio_config(GPIOC, (1u << 10) | (1u << 11) | (1u << 12), GPIO_CFG_AF_PP);

  /* Chip select on PD12, idle high. */
  gpio_config(GPIOD, 1u << 12, GPIO_CFG_OUT_PP);
  gpio_set(GPIOD, 1u << 12);

  SPI3->ctrl1 = 0;
  SPI3->ctrl2 = 0;
  /* master, software CS, 8-bit, mode 0, clock /8 = 15 MHz */
  SPI3->ctrl1 = SPI_CTRL1_MSTEN | SPI_CTRL1_SWCSEN | SPI_CTRL1_SWCSIL |
                SPI_CTRL1_MDIV_L(2) | SPI_CTRL1_SPIEN;
}

uint8_t spi3_xfer(uint8_t data)
{
  while (!(SPI3->sts & SPI_STS_TDBE)) {
  }
  SPI3->dt = data;
  while (!(SPI3->sts & SPI_STS_RDBF)) {
  }
  return (uint8_t)SPI3->dt;
}

void flash_cs(int active)
{
  if (active) {
    gpio_clear(GPIOD, 1u << 12);
  } else {
    gpio_set(GPIOD, 1u << 12);
  }
}

void w25q_reset(void)
{
  /* The vendor IAP bootloader uses the same W25Q64 as its virtual disk and
   * may leave it in continuous-read or power-down mode.  Reset it before the
   * application uses the standard 0x03/0x9F commands. */
  flash_cs(1);
  spi3_xfer(0xAB);          /* release power-down */
  flash_cs(0);
  delay_ms(2);

  flash_cs(1);
  spi3_xfer(0x66);          /* enable reset */
  flash_cs(0);
  delay_ms(1);

  flash_cs(1);
  spi3_xfer(0x99);          /* reset device */
  flash_cs(0);
  delay_ms(2);
}

uint32_t flash_read_jedec_id(void)
{
  flash_cs(1);
  spi3_xfer(0x9F);
  uint32_t id = (uint32_t)spi3_xfer(0xFF) << 16;
  id |= (uint32_t)spi3_xfer(0xFF) << 8;
  id |= (uint32_t)spi3_xfer(0xFF);
  flash_cs(0);
  return id;
}

uint32_t flash_read_mid(void)
{
  flash_cs(1);
  spi3_xfer(0x90);
  spi3_xfer(0x00);
  spi3_xfer(0x00);
  spi3_xfer(0x00);
  uint32_t id = (uint32_t)spi3_xfer(0xFF) << 8;
  id |= (uint32_t)spi3_xfer(0xFF);
  flash_cs(0);
  return id;
}

/* ------------------------------------------------------------------ */
/* Keys                                                               */
/* ------------------------------------------------------------------ */
typedef struct {
  GPIO_Type *port;
  uint8_t pin;
  uint8_t code;
  uint8_t stable;
  uint8_t count;
} key_t;

static key_t keys[] = {
    {GPIOD, 2, 1, 0, 0},  {GPIOC, 9, 2, 0, 0},  {GPIOC, 7, 3, 0, 0},
    {GPIOC, 8, 4, 0, 0},  {GPIOC, 6, 5, 0, 0},  {GPIOD, 13, 6, 0, 0},
    {GPIOB, 15, 7, 0, 0}, {GPIOB, 14, 8, 0, 0}, {GPIOB, 13, 9, 0, 0},
};

void keys_init(void)
{
  CRM_APB2EN |= CRM_APB2EN_GPIOB | CRM_APB2EN_GPIOC | CRM_APB2EN_GPIOD;

  for (unsigned i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
    gpio_config(keys[i].port, 1u << keys[i].pin, GPIO_CFG_IN_PULL);
    gpio_set(keys[i].port, 1u << keys[i].pin); /* pull-up */
  }
}

int keys_scan(void)
{
  for (unsigned i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
    key_t *k = &keys[i];
    int pressed = ((k->port->idt & (1u << k->pin)) == 0);
    if (pressed != k->stable) {
      if (++k->count >= 2) {
        k->stable = (uint8_t)pressed;
        k->count = 0;
        if (pressed) {
          return k->code;
        }
      }
    } else {
      k->count = 0;
    }
  }
  return 0;
}

/* ------------------------------------------------------------------ */
/* LCD on XMC bank 1                                                  */
/* ------------------------------------------------------------------ */
static void lcd_cmd(uint8_t cmd)
{
  LCD_CMD = cmd;
}

static void lcd_data(uint16_t data)
{
  LCD_DATA = data;
}

void lcd_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
  lcd_cmd(0x2A);
  lcd_data(x0 >> 8);
  lcd_data(x0 & 0xFF);
  lcd_data(x1 >> 8);
  lcd_data(x1 & 0xFF);
  lcd_cmd(0x2B);
  lcd_data(y0 >> 8);
  lcd_data(y0 & 0xFF);
  lcd_data(y1 >> 8);
  lcd_data(y1 & 0xFF);
  lcd_cmd(0x2C);
}

void lcd_write_pixels(const uint16_t *pixels, uint32_t count)
{
  while (count--) {
    LCD_DATA = *pixels++;
  }
}

static void lcd_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                          uint16_t color)
{
  if (!w || !h) {
    return;
  }
  lcd_set_window(x, y, (uint16_t)(x + w - 1), (uint16_t)(y + h - 1));
  uint32_t n = (uint32_t)w * h;
  while (n--) {
    LCD_DATA = color;
  }
}

int lcd_init(void)
{
  CRM_APB2EN |= CRM_APB2EN_GPIOD | CRM_APB2EN_GPIOE;
  CRM_AHBEN |= CRM_AHBEN_XMC;

  /* PD3 = power hold, PD6 = LCD/FPGA reset. */
  gpio_config(GPIOD, (1u << 3) | (1u << 6), GPIO_CFG_OUT_PP);
  gpio_set(GPIOD, 1u << 3);

  /* XMC bank1 pin mux, recovered from main:
   *   0x0802952E  GPIOD 0,1,8,9,10,14,15  -> AF
   *   0x0802954A  GPIOE 7..15             -> AF
   *   0x08029574  GPIOD 4,5,7,11          -> AF
   * The bootloader leaves these unconfigured on a normal boot; without this
   * the 8080 bus never reaches the panel and the screen stays white. */
  gpio_config(GPIOD, 0xC703u, GPIO_CFG_AF_PP);
  gpio_config(GPIOE, 0xFF80u, GPIO_CFG_AF_PP);
  gpio_config(GPIOD, 0x08B0u, GPIO_CFG_AF_PP);

  gpio_set(GPIOD, 1u << 6);
  delay_ms(1);
  gpio_clear(GPIOD, 1u << 6);
  delay_ms(20);
  gpio_set(GPIOD, 1u << 6);
  delay_ms(120);

  /* XMC bank1: 16-bit SRAM-like 8080 bus, write timing enabled. */
  XMC_BK1CTRL1 = 0x5010u;
  XMC_BK1TMG1 = 0x02020424u;
  XMC_BK1TMGWR1 = 0x02020202u;
  XMC_EXT1 = (XMC_EXT1 & ~0xFF00u & ~0xFFu) | 0x08u;
  XMC_BK1CTRL1 |= 1u;

  lcd_cmd(0x11); /* sleep out */
  delay_ms(120);

  lcd_cmd(0x36);
  lcd_data(0x00);
  lcd_cmd(0x3A);
  lcd_data(0x05); /* 16 bpp */
  lcd_cmd(0xB2);
  lcd_data(0x0C);
  lcd_data(0x0C);
  lcd_data(0x00);
  lcd_data(0x33);
  lcd_data(0x33);
  lcd_cmd(0xB7);
  lcd_data(0x35);
  lcd_cmd(0xBB);
  lcd_data(0x28);
  lcd_cmd(0xC0);
  lcd_data(0x2C);
  lcd_cmd(0xC2);
  lcd_data(0x01);
  lcd_cmd(0xC3);
  lcd_data(0x0B);
  lcd_cmd(0xC4);
  lcd_data(0x20);
  lcd_cmd(0xC6);
  lcd_data(0x0F);
  lcd_cmd(0xD0);
  lcd_data(0xA4);
  lcd_data(0xA1);

  lcd_cmd(0xE0);
  lcd_data(0xD0);
  lcd_data(0x01);
  lcd_data(0x08);
  lcd_data(0x0F);
  lcd_data(0x11);
  lcd_data(0x2A);
  lcd_data(0x36);
  lcd_data(0x55);
  lcd_data(0x44);
  lcd_data(0x3A);
  lcd_data(0x0B);
  lcd_data(0x06);
  lcd_data(0x11);
  lcd_data(0x20);

  lcd_cmd(0xE1);
  lcd_data(0xD0);
  lcd_data(0x02);
  lcd_data(0x07);
  lcd_data(0x0A);
  lcd_data(0x0B);
  lcd_data(0x18);
  lcd_data(0x34);
  lcd_data(0x43);
  lcd_data(0x4A);
  lcd_data(0x2B);
  lcd_data(0x1B);
  lcd_data(0x1C);
  lcd_data(0x22);
  lcd_data(0x1F);

  lcd_cmd(0x29); /* display on */
  delay_ms(20);

  lcd_cmd(0x36);
  lcd_data(0x60); /* landscape, MX|MV */
  return 0;
}

void lcd_fill(uint16_t color)
{
  lcd_fill_rect(0, 0, 320, 240, color);
}

void lcd_color_bars(void)
{
  static const uint16_t bars[8] = {
      0xF800, 0xFFE0, 0x07E0, 0x07FF, 0x001F, 0xF81F, 0xFFFF, 0x0000};
  for (int i = 0; i < 8; i++) {
    lcd_fill_rect((uint16_t)(i * 40), 0, 40, 224, bars[i]);
  }
}

void lcd_text_status(int dma_ok, int charger, int key)
{
  /* No font here: draw a simple status strip on the bottom 16 rows. */
  lcd_fill_rect(0, 224, 320, 16, 0x0000);
  lcd_fill_rect(0, 224, 64, 16, dma_ok ? 0x07E0 : 0xF800);
  lcd_fill_rect(64, 224, 64, 16, charger ? 0x07FF : 0x4208);
  lcd_fill_rect(128, 224, 64, 16, 0xFFFF);
  if (key >= 1 && key <= 9) {
    lcd_fill_rect((uint16_t)(160 + (key - 1) * 16), 224, 16, 16, 0xFFE0);
  }
}

/* ------------------------------------------------------------------ */
/* Backlight / PWM outputs (best-effort copy of FUN_08019F38)         */
/* ------------------------------------------------------------------ */
void backlight_init(void)
{
  CRM_APB2EN |= CRM_APB2EN_GPIOA | CRM_APB2EN_GPIOB |
                (1u << 19) | (1u << 21); /* TMR9, TMR11 */
  CRM_APB1EN |= (1u << 8);               /* TMR14 */

  gpio_config(GPIOA, (1u << 2) | (1u << 3) | (1u << 7), GPIO_CFG_AF_PP);
  gpio_config(GPIOB, 1u << 9, GPIO_CFG_AF_PP);

  /* TMR9 CH1/CH2: ~1 kHz PWM, 50% duty. */
  TMR9->c1dt = 50;
  TMR9->c2dt = 50;
  TMR9->div = 2399; /* 240 MHz / 100 kHz - 1 */
  TMR9->pr = 99;
  TMR9->swevt = 1;
  TMR9->ctrl2 = (TMR9->ctrl2 & ~0x500u) | 0x500u;
  TMR9->cm1 |= 0x7070u;
  TMR9->cctrl |= 0x33u;
  TMR9->brk |= 0x8000u;
  TMR9->ctrl1 = (TMR9->ctrl1 & ~0x70u) | 1u;

  /* TMR11 CH1 (PB9) is the buzzer.  The stock app leaves C1DT at 0 and
   * only pulses it for key beeps, so keep it silent by default. */
  TMR11->c1dt = 0;
  TMR11->div = 1199; /* 240 MHz / 200 kHz - 1 */
  TMR11->pr = 99;
  TMR11->swevt = 1;
  TMR11->ctrl2 = (TMR11->ctrl2 & ~0x100u) | 0x100u;
  TMR11->cm1 |= 0x70u;
  TMR11->cctrl |= 3u;
  TMR11->brk |= 0x8000u;
  TMR11->ctrl1 = (TMR11->ctrl1 & ~0x70u) | 1u;

  /* TMR14 CH1 (PA7): ~58.6 kHz, ~50% duty (stock app uses 0x834). */
  TMR14->c1dt = 0x800;
  TMR14->div = 0;
  TMR14->pr = 0xFFE;
  TMR14->swevt = 1;
  TMR14->ctrl2 = (TMR14->ctrl2 & ~0x100u) | 0x100u;
  TMR14->cm1 |= 0x70u;
  TMR14->cctrl |= 3u;
  TMR14->brk |= 0x8000u;
  TMR14->ctrl1 = (TMR14->ctrl1 & ~0x70u) | 1u;
}

void buzzer_off(void)
{
  TMR11->c1dt = 0;
}

void buzzer_beep(uint32_t ms)
{
  if (ms == 0u) {
    return;
  }
  TMR11->c1dt = 50;
  delay_ms(ms);
  TMR11->c1dt = 0;
}

/* ------------------------------------------------------------------ */
/* Reset / recovery                                                   */
/* ------------------------------------------------------------------ */
void clock_to_hick(void)
{
  /* Return the CRM to a reset-like state before handing control to the
   * bootloader.  This matters when SYSRESETREQ only resets the core and the
   * bootloader's SystemInit expects to start from HICK, not from our PLL. */
  CRM_CTRL |= CRM_CTRL_HICKEN;
  for (volatile uint32_t i = 0;
       i < 1000000u && !(CRM_CTRL & CRM_CTRL_HICKSTBL); i++) {
  }

  CRM_CFG &= ~CRM_CFG_SCLKSEL_MASK;
  for (volatile uint32_t i = 0;
       i < 1000000u && (CRM_CFG & CRM_CFG_SCLKSTS_MASK) != 0; i++) {
  }

  CRM_CTRL &= ~(CRM_CTRL_PLLEN | CRM_CTRL_HEXTEN | CRM_CTRL_CFDEN);
  CRM_CFG = 0;
  CRM_MISC1 = 0;
  CRM_MISC3 = 0;
}

void system_reset(void)
{
  /* Exact CMSIS / AT32 HAL NVIC_SystemReset sequence: complete outstanding
   * memory accesses first, keep the priority group, then request reset.
   * Mask interrupts so a pending USB/DMA handler cannot run in between. */
  __asm volatile("cpsid i" ::: "memory");
  clock_to_hick();
  __asm volatile("dsb sy" ::: "memory");
  SCB_AIRCR = (0x5FAu << 16) | (SCB_AIRCR & 0x700u) | (1u << 2);
  __asm volatile("dsb sy" ::: "memory");
  for (;;) {
    __asm volatile("nop");
  }
}

int key_is_down(int code)
{
  for (unsigned i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
    if (keys[i].code == code) {
      return (keys[i].port->idt & (1u << keys[i].pin)) == 0;
    }
  }
  return 0;
}

/* Key code -> printable button name.  Short presses are 1..9:
 *
 *   1 PWR (PD2)    2 RUN (PC9)    3 UP (PC7)     4 DOWN (PC8)
 *   5 MODE (PC6)   6 AUTO (PD13)  7 RIGHT (PB15) 8 OK (PB14)
 *   9 LEFT (PB13)
 *
 * RIGHT/OK/LEFT are the three-way wheel on the top edge of the case; PWR is
 * the small black notch at the bottom left of the screen and the rest are
 * front-panel buttons.  The stock long-press codes 0x0A..0x0E only exist
 * for K1/K2/K5/K6/K8 (PWR/RUN/MODE/AUTO/OK). */
const char *key_name(int code)
{
  static const char *const names[] = {
      "--",   "PWR", "RUN",  "UP",   "DOWN",
      "MODE", "AUTO", "RIGHT", "OK",  "LEFT",
      "PWR long", "RUN long", "MODE long", "AUTO long", "OK long",
  };

  if (code >= 0 && code < (int)(sizeof(names) / sizeof(names[0]))) {
    return names[code];
  }
  return "?";
}

/* ------------------------------------------------------------------ */
/* Power off                                                          */
/* ------------------------------------------------------------------ */
void power_off(void)
{
  /* The stock shutdown path turns the PWM off, then drives PD3 low and
   * halts.  PD3 is the power-hold / system-enable line: it is set high at
   * boot and cleared by shutdown_or_poweroff() at 0x0801B806. */
  TMR9->c1dt = 0;
  TMR9->c2dt = 0;
  TMR11->c1dt = 0;
  TMR14->c1dt = 0;

  /* Blank the panel before releasing the rail (harmless if power drops). */
  lcd_cmd(0x28); /* display off */
  lcd_cmd(0x10); /* sleep in */

  /* Stop the signal generator DMA/timer. */
  TMR6->ctrl1 &= ~1u;
  DAC->ctrl = 0;

  /* Release the power hold. */
  gpio_clear(GPIOD, 1u << 3);

  /* If the rail does not drop immediately, park the CPU. */
  SYST_CSR = 0;
  __asm volatile("cpsid i");
  while (1) {
    __asm volatile("wfi");
  }
}

/* ------------------------------------------------------------------ */
/* DAC / signal generator                                             */
/* ------------------------------------------------------------------ */
static const uint16_t sine_table[100] = {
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

void dac_init(void)
{
  CRM_APB2EN |= CRM_APB2EN_GPIOA;
  CRM_AHBEN |= CRM_AHBEN_DMA2;
  CRM_APB1EN |= CRM_APB1EN_TMR6 | CRM_APB1EN_DAC;

  /* PA4 = DAC1_OUT, analog. */
  gpio_config(GPIOA, 1u << 4, GPIO_CFG_ANALOG);

  DAC->ctrl = 0;
  DAC->d1dth12r = 2048;
  DAC->ctrl = DAC_CTRL_D1EN | DAC_CTRL_D1OBDIS | DAC_CTRL_D1TRGEN |
               DAC_CTRL_D1DMAEN;

  /* TMR6: update event = DAC/DMA trigger. 100 samples/period, 1 kHz output:
   * timer_clk / (1199+1) / (1+1) / 100 = 1 kHz. */
  TMR6->ctrl1 = 0;
  TMR6->ctrl2 = (TMR6->ctrl2 & ~0x70u) | 0x20u; /* MMS = update */
  TMR6->div = 1199;
  TMR6->pr = 1;
  /* Overflow DMA request enable (TMR6 IDEN bit 8).  Without this the timer
   * never issues a request to DMA2 channel 3, the transfer counter stays at
   * its initial value and dac_dma_running() falls back to software stepping.
   * TMR4 in dso510_scope.c needs the same bit for its capture channel. */
  TMR6->iden |= TMR_IDEN_OVFDEN;
  TMR6->swevt = 1;

  /* DMA2 channel 3: memory -> DAC1 data register, circular, 100 halfwords.
   * DAC1 is hard-wired to this channel, so the flexible request mux must stay
   * *disabled* (DMA_SRC_SEL1 bit 24).  Enabling it reroutes channel 3 to the
   * mux source and the DAC requests are never seen (verified on hardware:
   * with flex on, no request id 0x00..0xFF moves the transfer counter). */
  DMA_Channel_Type *ch = DMA_CH(DMA2_BASE, 3);
  DMA_SRC_SEL1(DMA2_BASE) &= ~(1u << 24);
  ch->ctrl = 0;
  ch->dtcnt = 100;
  ch->paddr = (uint32_t)&DAC->d1dth12r;
  ch->maddr = (uint32_t)sine_table;
  DMA_CLR(DMA2_BASE) = 0xF00u;
  ch->ctrl = 0x06B1u; /* chen, mem->periph, loop, minc, 32/16-bit */
}

void dac_start(void)
{
  TMR6->ctrl1 |= 1u;
}

void dac_stop(void)
{
  TMR6->ctrl1 &= ~1u;
  DAC->ctrl = 0;
}

int dac_dma_running(void)
{
  DMA_Channel_Type *ch = DMA_CH(DMA2_BASE, 3);

  /* Channel 3 full-transfer flag is bit 9 of the DMA status register. */
  if (DMA_STS(DMA2_BASE) & (1u << 9)) {
    DMA_CLR(DMA2_BASE) = (1u << 9);
    return 1;
  }

  uint32_t first = ch->dtcnt & 0xFFFFu;
  delay_ms(5);
  uint32_t second = ch->dtcnt & 0xFFFFu;
  if (first == 100u && second == 100u) {
    /* DMA never moved: stop TMR6 and switch the DAC to direct writes. */
    TMR6->ctrl1 &= ~1u;
    DAC->ctrl = DAC_CTRL_D1EN | DAC_CTRL_D1OBDIS;
    return 0;
  }
  return 1;
}

void dac_software_step(void)
{
  static uint32_t idx;
  DAC->d1dth12r = sine_table[idx % 100u];
  DAC->swtrg = 1u;
  idx++;
}

/* ------------------------------------------------------------------ */
/* Internal flash / bootloader flag                                   */
/* ------------------------------------------------------------------ */

#define FLASH_REG_BASE   0x40022000u
#define FLASH_UNLOCK     (*(volatile uint32_t *)(FLASH_REG_BASE + 0x04u))
#define FLASH_STS        (*(volatile uint32_t *)(FLASH_REG_BASE + 0x0Cu))
#define FLASH_CTRL       (*(volatile uint32_t *)(FLASH_REG_BASE + 0x10u))
#define FLASH_ADDR       (*(volatile uint32_t *)(FLASH_REG_BASE + 0x14u))

#define FLASH_STS_OBF    0x00000001u
#define FLASH_STS_PRGMERR 0x00000004u
#define FLASH_STS_EPPERR 0x00000010u
#define FLASH_STS_ODF    0x00000020u
#define FLASH_CTRL_SER   0x00000002u
#define FLASH_CTRL_ERSTR 0x00000040u
#define FLASH_CTRL_OPLK  0x00000080u

/* The vendor IAP bootloader stores its "upgrade complete" flag in the last
 * 2 KiB sector before the application.  DSO-510 app base 0x08007000 means
 * the flag word lives at 0x08006800.  The official AT32 MSC-IAP demo uses
 * the same magic (ASCII "ATK8" little-endian). */
#define IAP_FLAG_ADDR    0x08006800u
#define IAP_FLAG_MAGIC   0x41544B38u
#define IAP_FLAG_BLANK   0xFFFFFFFFu

uint32_t iap_flag_read(void)
{
  return *(volatile uint32_t *)IAP_FLAG_ADDR;
}

static int flash_wait_idle(void)
{
  for (uint32_t i = 0; i < 0x00400000u; i++) {
    if ((FLASH_STS & FLASH_STS_OBF) == 0u) {
      return 0;
    }
  }
  return -1;
}

int flash_internal_erase_page(uint32_t address)
{
  if ((address & 0x7FFu) != 0u) {
    return -2;
  }
  if (flash_wait_idle() != 0) {
    return -3;
  }

  FLASH_UNLOCK = 0x45670123u;
  FLASH_UNLOCK = 0xCDEF89ABu;

  /* Wait for the controller to acknowledge the unlock. */
  for (uint32_t i = 0; i < 0x00100000u; i++) {
    if ((FLASH_CTRL & FLASH_CTRL_OPLK) == 0u) {
      break;
    }
  }

  FLASH_STS = FLASH_STS_ODF | FLASH_STS_PRGMERR | FLASH_STS_EPPERR;
  FLASH_CTRL |= FLASH_CTRL_SER;
  FLASH_ADDR = address;
  FLASH_CTRL |= FLASH_CTRL_ERSTR;

  int rc = -4;
  for (uint32_t i = 0; i < 0x00400000u; i++) {
    uint32_t sts = FLASH_STS;
    if ((sts & FLASH_STS_OBF) == 0u) {
      if (sts & (FLASH_STS_PRGMERR | FLASH_STS_EPPERR)) {
        rc = -5;
      } else {
        rc = 0;
      }
      break;
    }
  }

  FLASH_CTRL &= ~FLASH_CTRL_SER;
  FLASH_CTRL |= FLASH_CTRL_OPLK;

  if (rc == 0 && *(volatile uint32_t *)address != IAP_FLAG_BLANK) {
    rc = -6;
  }
  return rc;
}

int iap_request(void)
{
  uint32_t flag = iap_flag_read();

  if (flag == IAP_FLAG_MAGIC) {
    int rc = flash_internal_erase_page(IAP_FLAG_ADDR);
    if (rc != 0) {
      return rc;
    }
    if (iap_flag_read() != IAP_FLAG_BLANK) {
      return -7;
    }
    return 0;
  }

  if (flag == IAP_FLAG_BLANK) {
    /* Already clear: the bootloader should stay in IAP on reset. */
    return 0;
  }

  /* Unknown layout: refuse rather than erase something that may be code. */
  return -8;
}

/* ------------------------------------------------------------------ */
/* Analog front end: input range / attenuator switch                   */
/* ------------------------------------------------------------------ */
/* Recovered from the stock app (`FUN_08008834`).  PC4, PE6, PE5 and PE4
 * select the input divider; PC5 is a separate strap.  The switch control
 * inputs are high impedance, so the stock firmware configures them as inputs
 * and uses the *pull* direction (SCR/CLR while the pin is a pull-up/pull-down
 * input) to drive them.
 *
 * The custom firmware did not do this at all: the pins stayed in their reset
 * state, no divider was selected and the ADC input floated - captures were
 * noise near the bottom of the range and no probe signal ever arrived, which
 * is why the probe calibration could never work. */
#define FRONTEND_SETTINGS_ADDR 0x08006000u

/* bit3 = PC4, bit2 = PE6, bit1 = PE5, bit0 = PE4 (high = pull-up) */
static const uint8_t frontend_pattern[10] = {
    0x8u | 0x4u,         /* 0: 1 1 0 0 */
    0x8u,                /* 1: 1 0 0 0 */
    0x8u | 0x4u | 0x2u,  /* 2: 1 1 1 0 */
    0x8u | 0x1u,         /* 3: 1 0 0 1 */
    0x8u | 0x4u | 0x1u,  /* 4: 1 1 0 1 */
    0x0u,                /* 5: 0 0 0 0 */
    0x4u,                /* 6: 0 1 0 0 */
    0x2u,                /* 7: 0 0 1 0 */
    0x1u,                /* 8: 0 0 0 1 */
    0x4u | 0x1u,         /* 9: 0 1 0 1 */
};

static int s_frontend_range;

/* Range code the stock app keeps in its settings page (0..9). */
int frontend_saved_range(void)
{
  uint32_t settings = *(volatile uint32_t *)FRONTEND_SETTINGS_ADDR;
  uint32_t code = (settings >> 16) & 0xFFu;
  return (code <= 9u) ? (int)code : 0;
}

void frontend_set_range(int range)
{
  if (range < 0 || range > 9) {
    range = 0;
  }
  uint8_t bits = frontend_pattern[range];

  CRM_APB2EN |= CRM_APB2EN_GPIOC | CRM_APB2EN_GPIOE;
  gpio_config(GPIOC, 1u << 4, GPIO_CFG_IN_PULL);
  gpio_config(GPIOE, (1u << 4) | (1u << 5) | (1u << 6), GPIO_CFG_IN_PULL);

  if (bits & 0x8u) {
    gpio_set(GPIOC, 1u << 4);
  } else {
    gpio_clear(GPIOC, 1u << 4);
  }
  if (bits & 0x4u) {
    gpio_set(GPIOE, 1u << 6);
  } else {
    gpio_clear(GPIOE, 1u << 6);
  }
  if (bits & 0x2u) {
    gpio_set(GPIOE, 1u << 5);
  } else {
    gpio_clear(GPIOE, 1u << 5);
  }
  if (bits & 0x1u) {
    gpio_set(GPIOE, 1u << 4);
  } else {
    gpio_clear(GPIOE, 1u << 4);
  }

  s_frontend_range = range;
}

int frontend_range(void)
{
  return s_frontend_range;
}

void frontend_init(void)
{
  CRM_APB2EN |= CRM_APB2EN_GPIOC | CRM_APB2EN_GPIOE;

  /* PC5 is a strap, not part of the divider: the stock app pulls it low when
   * the low byte of the saved settings is 0 (the factory value). */
  gpio_config(GPIOC, 1u << 5, GPIO_CFG_IN_PULL);
  if (((*(volatile uint32_t *)FRONTEND_SETTINGS_ADDR >> 8) & 0xFFu) == 0u) {
    gpio_clear(GPIOC, 1u << 5);
  } else {
    gpio_set(GPIOC, 1u << 5);
  }

  frontend_set_range(frontend_saved_range());
}

/* ------------------------------------------------------------------ */
/* Battery / charger                                                  */
/* ------------------------------------------------------------------ */
int charger_present(void)
{
  /* PA8 is active-low on the DSO-510: the stock battery monitor treats
   * GPIOA.IDT bit 8 == 0 as charger/USB present. */
  return (((GPIOA->idt >> 8) & 1u) == 0u) ? 1 : 0;
}

/*
 * Voltage -> capacity table recovered from the stock power monitor
 * (thresholds at 0x08009740..0x08009780, single Li-ion cell).  A reading
 * strictly above a threshold takes that level.
 */
static const struct {
  uint16_t mv;
  uint8_t pct;
} s_batt_table[] = {
    {4060u, 100u}, {3980u, 90u}, {3920u, 80u}, {3870u, 70u},
    {3820u, 60u},  {3790u, 50u}, {3770u, 40u}, {3740u, 30u},
    {3680u, 15u},
};

/*
 * Battery voltage: ADC1 channel 13 on PC3, through the on-board divider.
 * The sequence below is the one the stock power monitor (FUN_08009408) and
 * the stock bring-up use: one conversion (OSN1 = channel 13) with the
 * longest sample time, ordinary group triggered by software.
 *
 * ADC1 is owned by the RTOS `house` task; do not call battery_read() from
 * another task or from an interrupt.
 */
int battery_init(void)
{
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
    rc = -1;                        /* calibration init never finished */
  }
  ADC1->ctrl2 |= ADC_CTRL2_ADCAL;
  for (uint32_t i = 0; i < 100000u && (ADC1->ctrl2 & ADC_CTRL2_ADCAL); i++) {
  }
  if ((ADC1->ctrl2 & ADC_CTRL2_ADCAL) != 0u) {
    rc = -2;                        /* calibration never finished */
  }

  /* Prime the pipeline so the first real sample is not a reset value. */
  uint16_t dummy = 0u;
  if (rc == 0 && battery_read(&dummy) != 0) {
    rc = -3;                        /* converter does not produce OCCE */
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
  return 0;
}
