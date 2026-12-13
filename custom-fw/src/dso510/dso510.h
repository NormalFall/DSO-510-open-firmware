#ifndef DSO510_H
#define DSO510_H

#include <stdint.h>

#include "regs.h"
#include "gui.h"

/* Convenience: clock + SysTick + UART + SPI + keys + LCD + DAC + scope. */
void dso510_init(uint32_t uart_baud);

void clock_init(void);
void systick_init(void);
uint32_t millis(void);
void delay_ms(uint32_t ms);

void gpio_config(void *port, uint16_t pins, uint8_t cfg_nibble);
void gpio_set(void *port, uint16_t pins);
void gpio_clear(void *port, uint16_t pins);
void gpio_lock(void *port, uint16_t pins);

void uart1_init(uint32_t baud);
void uart_putc(char c);
void uart_puts(const char *s);
int uart_getc(void);
void uart_printf(const char *fmt, ...);

void spi3_init(void);
uint8_t spi3_xfer(uint8_t data);
void flash_cs(int active);
void w25q_reset(void);
uint32_t flash_read_jedec_id(void);
uint32_t flash_read_mid(void);

void keys_init(void);
int keys_scan(void);
/* Key codes as returned by keys_scan() and printed by key_name(). */
#define KEY_PWR   1
#define KEY_RUN   2
#define KEY_UP    3
#define KEY_DOWN  4
#define KEY_MODE  5
#define KEY_AUTO  6
#define KEY_RIGHT 7
#define KEY_OK    8
#define KEY_LEFT  9
/* Human-readable button name for a key code: "PWR".."LEFT", "--" for 0 */
const char *key_name(int code);

int lcd_init(void);
void lcd_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
void lcd_write_pixels(const uint16_t *pixels, uint32_t count);
void lcd_fill(uint16_t color);
void lcd_color_bars(void);
void lcd_text_status(int dma_ok, int charger, int key);

void backlight_init(void);
void buzzer_off(void);
void buzzer_beep(uint32_t ms);
void power_off(void);
void system_reset(void);
void clock_to_hick(void);
int key_is_down(int code);
void dac_init(void);
void dac_start(void);
void dac_stop(void);
int dac_dma_running(void);
void dac_software_step(void);

int charger_present(void);

/* ------------------------------------------------------------------ */
/* Analog front end (input range / attenuator switch)                 */
/* ------------------------------------------------------------------ */
/* PC4, PE6, PE5, PE4 select the input divider, PC5 is a strap.  Without
 * this the ADC input floats: captures are noise and no probe signal arrives.
 * The default range comes from the stock settings page (0x08006000). */
void frontend_init(void);
void frontend_set_range(int range);   /* 0..9, out of range clamps to 0 */
int frontend_range(void);             /* range currently selected */
int frontend_saved_range(void);       /* range stored in the settings page */

/* ------------------------------------------------------------------ */
/* Battery (ADC1 channel 13 on PC3, through the on-board divider)     */
/* ------------------------------------------------------------------ */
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

#define BATTERY_ADC_CHANNEL 13

int battery_init(void);                    /* 0 = ADC calibrated + primed */
int battery_read(uint16_t *raw);          /* one conversion, 0 = ok */
uint32_t battery_adc_mv(uint16_t raw);    /* ADC pin voltage, 3.3 V ref */
uint32_t battery_mv(uint16_t raw);        /* pack voltage, divider applied */
uint32_t battery_percent(uint32_t mv);    /* stock voltage table */
int battery_selftest(void);               /* table/scaling self-check, 0 = ok */

uint32_t iap_flag_read(void);
int flash_internal_erase_page(uint32_t address);
int iap_request(void);

/* ------------------------------------------------------------------ */
/* Oscilloscope front end                                             */
/* ------------------------------------------------------------------ */
typedef enum {
  DSO510_TRIG_RISING = 0,
  DSO510_TRIG_FALLING = 1,
} dso510_trigger_edge_t;

int dso510_scope_init(void);
int dso510_scope_capture(uint8_t *buf, uint32_t count, uint32_t sample_rate);
uint32_t dso510_scope_last_rate(void);
uint32_t dso510_scope_find_trigger(const int16_t *buf, uint32_t count,
                                   int16_t level, dso510_trigger_edge_t edge);
/* CSV dump; `mv` only labels the units of the (already calibrated) samples. */
void dso510_scope_print_csv(const int16_t *buf, uint32_t count,
                            uint32_t sample_rate, int mv);

#endif /* DSO510_H */
