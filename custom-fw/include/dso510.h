#ifndef DSO510_H
#define DSO510_H

#include <stdint.h>

#include "dso510_regs.h"
#include "dso510_gui.h"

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
uint32_t dso510_scope_find_trigger(const uint8_t *buf, uint32_t count,
                                   uint8_t level,
                                   dso510_trigger_edge_t edge);
void dso510_scope_print_csv(const uint8_t *buf, uint32_t count,
                            uint32_t sample_rate);

#endif /* DSO510_H */
