/*
 * DSO-510 custom firmware - peripheral explorer with serial console.
 *
 * Boots through the vendor IAP loader and demonstrates the recovered map:
 *   - 240 MHz clock tree
 *   - USART1 console on PA9 (TX) / PA10 (RX), 115200 8N1
 *   - W25Q64 JEDEC ID over SPI3
 *   - ST7789-class LCD over XMC bank1 (colour bars + status strip)
 *   - nine keys (press codes 1..9)
 *   - DAC1 sine wave on PA4 via TMR6 + DMA2 channel 3
 *   - charger/USB detect on PA8
 *
 * Console commands: help, info, flash, keys, lcd, sine on|off, off, iap.
 */

#include "dso510_regs.h"
#include "dso510.h"
#include "usb_serial.h"
#include "dso510_update.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static int g_last_key;
static int g_dma_ok = -1;
static uint32_t g_flash_id;
static uint32_t g_flash_mid;
static uint8_t scope_buf[1024];
static uint32_t g_scope_len;
static uint32_t g_scope_rate;
static uint32_t g_scope_trig;
static uint8_t g_scope_min;
static uint8_t g_scope_max;
static int g_ui_dirty = 1;

__attribute__((section(".noinit"))) static volatile uint32_t g_boot_magic;
__attribute__((section(".noinit"))) static volatile uint32_t g_boot_count;

static void banner(void)
{
  uart_puts("\n\n");
  uart_puts("========================================\n");
  uart_puts(" DSO-510 custom firmware (RE build)\n");
  uart_puts(" AT32F403AVGT7 @ 240 MHz\n");
  uart_puts("========================================\n");
  uart_puts(" clocks : HEXT 8 MHz -> PLL 240 MHz\n");
  uart_puts("          AHB 240, APB1/2 120 MHz\n");
  uart_puts(" uart   : USART1 PA9 TX / PA10 RX, 115200 8N1\n");
  uart_puts(" flash  : W25Q64 on SPI3, CS PD12\n");
  uart_puts(" lcd    : XMC bank1, cmd 0x6001FFFE, data 0x60020000\n");
  uart_puts(" keys   : PB13/14/15, PC6/7/8/9, PD2/PD13\n");
  uart_puts(" dac    : PA4, TMR6 + DMA2 C3\n");
  uart_puts("========================================\n");
  uart_puts("type 'help' for commands\n");
}

static void print_help(void)
{
  uart_puts("commands:\r\n");
  uart_puts("  help        this text\r\n");
  uart_puts("  info        uptime, key, charger, DMA state\r\n");
  uart_puts("  flash       read W25Q64 JEDEC/MID\r\n");
  uart_puts("  keys        raw state of keys 1..9\r\n");
  uart_puts("  lcd         re-init LCD and redraw the status page\r\n");
  uart_puts("  sine on     start DAC sine\r\n");
  uart_puts("  sine off    stop DAC sine\r\n");
  uart_puts("  buzzer off  silence the buzzer\r\n");
  uart_puts("  scope [n] [hz]  capture external ADC and print CSV\r\n");
  uart_puts("  selftest    run peripheral checks\r\n");
  uart_puts("  off         power off (drives PD3 low)\r\n");
  uart_puts("  iap hold    reset and wait for OK-held (physical key)\r\n");
  uart_puts("  iapflag     show the bootloader upgrade flag\r\n");
  uart_puts("  dump [a] [n] hex dump internal flash (default 08000000 7000)\r\n");
  uart_puts("  locktest    verify PD13 GPIO write-protect lock\r\n");
  uart_puts("  update <len> <crc32>  stage and program a new app image\r\n");
}

static void draw_ui(void)
{
  const uint16_t bg = 0x0000;
  const uint16_t label = 0x8410;
  const uint16_t value = 0xFFFF;
  const uint16_t accent = 0xFFE0;
  const uint16_t good = 0x07E0;
  const uint16_t bad = 0xF800;

  gui_clear(bg);
  gui_fill_rect(0, 0, 320, 24, 0x001F);
  gui_text(6, 4, "DSO-510 RE", 0xFFFF, 0x001F, 2);
  gui_printf(200, 8, 0xC618, 0x001F, 1, "boot %lu",
             (unsigned long)g_boot_count);
  gui_text(270, 8, "USB", usb_serial_connected() ? 0x07E0 : 0x4208,
           0x001F, 1);

  const int y = 30;
  const int dy = 20;

  gui_text(8, y, "Uptime", label, bg, 1);
  gui_printf(80, y, value, bg, 2, "%lu s",
             (unsigned long)(millis() / 1000u));

  gui_text(8, y + dy, "Flash", label, bg, 1);
  gui_printf(80, y + dy, value, bg, 2, "%06lX", (unsigned long)g_flash_id);

  gui_text(8, y + 2 * dy, "Charger", label, bg, 1);
  int chg = charger_present();
  gui_printf(80, y + 2 * dy, chg ? good : bad, bg, 2, "%s",
             chg ? "yes" : "no");

  gui_text(8, y + 3 * dy, "Key", label, bg, 1);
  gui_printf(80, y + 3 * dy, accent, bg, 2, "%d", g_last_key);

  const int rx = 168;
  const int rv = 232;

  gui_text(rx, y, "DMA", label, bg, 1);
  gui_printf(rv, y, g_dma_ok > 0 ? good : accent, bg, 2, "%s",
             g_dma_ok > 0 ? "run" : (g_dma_ok == 0 ? "sw" : "?"));

  gui_text(rx, y + dy, "Rate", label, bg, 1);
  gui_printf(rv, y + dy, value, bg, 2, "%lu kHz",
             (unsigned long)(g_scope_rate / 1000u));

  gui_text(rx, y + 2 * dy, "Samples", label, bg, 1);
  gui_printf(rv, y + 2 * dy, value, bg, 2, "%lu",
             (unsigned long)g_scope_len);

  gui_text(rx, y + 3 * dy, "Min/Max", label, bg, 1);
  gui_printf(rv, y + 3 * dy, value, bg, 2, "%u/%u", g_scope_min, g_scope_max);

  gui_text(8, y + 4 * dy, "Trig", label, bg, 1);
  gui_printf(80, y + 4 * dy, value, bg, 2, "%lu",
             (unsigned long)g_scope_trig);
  gui_text(168, y + 4 * dy, "serial: help / scope", label, bg, 1);

  gui_text(8, 126, "Scope capture (PB0-7, TMR4)", label, bg, 1);
  int py = 140;
  int ph = 240 - py - 4;
  if (g_scope_len > 0u) {
    gui_plot(8, py, 304, ph, scope_buf, g_scope_len, 0x07FF, bg);
  } else {
    gui_frame(8, py, 304, ph, 0x4208);
    gui_text(90, py + 40, "run: scope 512 100000", label, bg, 1);
  }
}

static void dump_region(uint32_t address, uint32_t length)
{
  static const char hex[] = "0123456789ABCDEF";
  char line[80];

  uart_printf("# dump %08lX %08lX\r\n", (unsigned long)address,
              (unsigned long)length);

  for (uint32_t offset = 0; offset < length; offset += 16u) {
    uint32_t row = address + offset;
    int p = 0;

    line[p++] = hex[(row >> 28) & 0xFu];
    line[p++] = hex[(row >> 24) & 0xFu];
    line[p++] = hex[(row >> 20) & 0xFu];
    line[p++] = hex[(row >> 16) & 0xFu];
    line[p++] = hex[(row >> 12) & 0xFu];
    line[p++] = hex[(row >> 8) & 0xFu];
    line[p++] = hex[(row >> 4) & 0xFu];
    line[p++] = hex[row & 0xFu];
    line[p++] = ':';
    line[p++] = ' ';

    uint32_t count = length - offset;
    if (count > 16u) {
      count = 16u;
    }
    for (uint32_t i = 0; i < count; i++) {
      uint8_t b = *(volatile uint8_t *)(row + i);
      line[p++] = hex[b >> 4];
      line[p++] = hex[b & 0xFu];
      line[p++] = ' ';
    }
    line[p++] = '\r';
    line[p++] = '\n';
    line[p] = '\0';
    uart_puts(line);
  }

  uart_puts("# end\r\n");
}

static void handle_command(const char *cmd)
{
  if (strcmp(cmd, "help") == 0) {
    print_help();
  } else if (strcmp(cmd, "info") == 0) {
    uart_printf("uptime   : %lu ms\r\n", (unsigned long)millis());
    uart_printf("last key : %d\r\n", g_last_key);
    uart_printf("charger  : %d\r\n", charger_present());
    uart_printf("dma      : %s\r\n",
                g_dma_ok > 0 ? "running" : (g_dma_ok == 0 ? "software" : "?"));
  } else if (strcmp(cmd, "flash") == 0) {
    g_flash_id = flash_read_jedec_id();
    g_flash_mid = flash_read_mid();
    uart_printf("JEDEC ID : 0x%06lX\r\n", (unsigned long)g_flash_id);
    uart_printf("MID/Dev  : 0x%04lX\r\n", (unsigned long)g_flash_mid);
    g_ui_dirty = 1;
  } else if (strcmp(cmd, "keys") == 0) {
    uart_puts("keys 1..9:");
    for (int i = 1; i <= 9; i++) {
      uart_printf(" %d=%d", i, key_is_down(i));
    }
    uart_puts("\r\n");
  } else if (strcmp(cmd, "lcd") == 0) {
    (void)lcd_init();
    gui_init();
    g_ui_dirty = 1;
    uart_puts("LCD re-initialised\r\n");
  } else if (strcmp(cmd, "sine on") == 0) {
    dac_init();
    dac_start();
    uart_puts("DAC sine on\r\n");
  } else if (strcmp(cmd, "sine off") == 0) {
    dac_stop();
    uart_puts("DAC sine off\r\n");
  } else if (strcmp(cmd, "buzzer off") == 0) {
    buzzer_off();
    uart_puts("buzzer off\r\n");
  } else if (strncmp(cmd, "scope", 5) == 0) {
    uint32_t count = 512u;
    uint32_t rate = 100000u;
    char *p = (char *)(cmd + 5);
    while (*p == ' ') p++;
    if (*p) {
      count = (uint32_t)strtoul(p, &p, 0);
      while (*p == ' ') p++;
      if (*p) {
        rate = (uint32_t)strtoul(p, &p, 0);
      }
    }
    if (count < 2u) count = 2u;
    if (count > sizeof(scope_buf)) count = sizeof(scope_buf);

    int rc = dso510_scope_capture(scope_buf, count, rate);
    if (rc != 0) {
      uart_printf("scope capture failed (timeout)\r\n");
    } else {
      uint32_t actual = dso510_scope_last_rate();
      uint32_t trig = dso510_scope_find_trigger(scope_buf, count, 128u,
                                                DSO510_TRIG_RISING);
      g_scope_len = count;
      g_scope_rate = actual;
      g_scope_trig = trig;
      g_scope_min = 255u;
      g_scope_max = 0u;
      for (uint32_t i = 0; i < count; i++) {
        if (scope_buf[i] < g_scope_min) g_scope_min = scope_buf[i];
        if (scope_buf[i] > g_scope_max) g_scope_max = scope_buf[i];
      }
      g_ui_dirty = 1;
      uart_printf("# capture ok count=%lu rate=%luHz trigger=%lu\r\n",
                  (unsigned long)count, (unsigned long)actual,
                  (unsigned long)trig);
      dso510_scope_print_csv(scope_buf, count, actual);
    }
  } else if (strcmp(cmd, "selftest") == 0) {
    uart_puts("selftest:\r\n");
    uart_printf("  clock       : %s (uptime %lu ms)\r\n",
                millis() != 0 ? "PASS" : "FAIL", (unsigned long)millis());
    uint32_t jedec = flash_read_jedec_id();
    uart_printf("  spi flash   : %s (0x%06lX)\r\n",
                (jedec != 0 && jedec != 0xFFFFFF) ? "PASS" : "FAIL",
                (unsigned long)jedec);
    uart_printf("  charger     : %d\r\n", charger_present());
    uart_printf("  keys        :");
    for (int i = 1; i <= 9; i++) uart_printf(" %d=%d", i, key_is_down(i));
    uart_puts("\r\n");
    int rc = dso510_scope_capture(scope_buf, 256u, 100000u);
    if (rc == 0) {
      uint8_t min = 0xFF, max = 0;
      for (int i = 0; i < 256; i++) {
        if (scope_buf[i] < min) min = scope_buf[i];
        if (scope_buf[i] > max) max = scope_buf[i];
      }
      g_scope_len = 256u;
      g_scope_rate = dso510_scope_last_rate();
      g_scope_min = min;
      g_scope_max = max;
      g_scope_trig = dso510_scope_find_trigger(scope_buf, 256u, 128u,
                                               DSO510_TRIG_RISING);
      g_ui_dirty = 1;
      uart_printf("  scope       : PASS (min=%u max=%u rate=%luHz)\r\n",
                  min, max, (unsigned long)dso510_scope_last_rate());
    } else {
      uart_puts("  scope       : FAIL (timeout)\r\n");
    }
    uart_printf("  dac dma     : %s\r\n",
                g_dma_ok > 0 ? "running" : "software/unknown");
  } else if (strncmp(cmd, "update", 6) == 0) {
    uint32_t length = 0;
    uint32_t crc = 0;
    char *p = (char *)(cmd + 6);
    while (*p == ' ') p++;
    if (*p) {
      length = (uint32_t)strtoul(p, &p, 0);
      while (*p == ' ') p++;
      if (*p) {
        crc = (uint32_t)strtoul(p, &p, 0);
      }
    }
    (void)dso510_update_begin(length, crc);
  } else if (strcmp(cmd, "locktest") == 0) {
    gpio_config(GPIOD, 1u << 13, GPIO_CFG_OUT_PP);
    gpio_clear(GPIOD, 1u << 13);
    gpio_lock(GPIOD, 1u << 13);
    gpio_config(GPIOD, 1u << 13, GPIO_CFG_IN_PULL);
    gpio_set(GPIOD, 1u << 13);
    uart_printf("locktest cfghr=%08lX idt=%08lX wpr=%08lX\r\n",
                (unsigned long)GPIOD->cfghr,
                (unsigned long)GPIOD->idt,
                (unsigned long)GPIOD->wpr);
  } else if (strncmp(cmd, "dump", 4) == 0) {
    uint32_t address = 0x08000000u;
    uint32_t length = 0x7000u;
    char *p = (char *)(cmd + 4);
    while (*p == ' ') p++;
    if (*p) {
      address = (uint32_t)strtoul(p, &p, 0);
      while (*p == ' ') p++;
      if (*p) {
        length = (uint32_t)strtoul(p, &p, 0);
      }
    }
    if (length > 0x10000u) {
      length = 0x10000u;
    }
    dump_region(address, length);
  } else if (strcmp(cmd, "off") == 0) {
    uart_puts("power off\r\n");
    power_off();
  } else if (strcmp(cmd, "iapflag") == 0) {
    uart_printf("IAP flag @0x08006800 = 0x%08lX (magic 0x%08lX)\r\n",
                (unsigned long)iap_flag_read(),
                (unsigned long)0x41544B38u);
  } else if (strcmp(cmd, "iap hold") == 0) {
    uart_puts("Hold OK now; resetting in 2 s...\r\n");
    delay_ms(2000);
    usb_serial_shutdown();
    system_reset();
  } else if (cmd[0] == '\0') {
    /* ignore empty line */
  } else {
    uart_printf("unknown command: %s (type help)\r\n", cmd);
  }
}

int main(void)
{
  uint32_t last_key_ms = 0;
  uint32_t last_ui_ms = 0;
  uint32_t held_since = 0;
  int held_key = 0;
  char line[80];
  unsigned line_len = 0;

  if (g_boot_magic != 0x424F4F54u) {
    g_boot_magic = 0x424F4F54u;
    g_boot_count = 0;
  }
  g_boot_count++;

  clock_init();
  systick_init();
  usb_serial_init();
  uart1_init(115200);

  banner();
  uart_puts("> ");

  spi3_init();
  w25q_reset();
  g_flash_id = flash_read_jedec_id();
  g_flash_mid = flash_read_mid();
  uart_printf("JEDEC ID : 0x%06lX\r\n", (unsigned long)g_flash_id);
  uart_printf("MID/Dev  : 0x%04lX\r\n", (unsigned long)g_flash_mid);
  uart_puts("> ");

  keys_init();

  backlight_init();
  uart_puts("LCD init...\r\n");
  (void)lcd_init();
  gui_init();
  uart_puts("LCD init done\r\n");

  dac_init();
  dac_start();
  uart_puts("DAC/TMR6/DMA2 started (1 kHz sine on PA4)\r\n");
  dso510_scope_init();
  uart_puts("scope front end ready (PB0-7 data, PB8 clock)\r\n");
  uart_puts("> ");
  draw_ui();
  gui_flush();

  while (1) {
    uint32_t now = millis();

    usb_serial_poll();

    if (dso510_update_active()) {
      dso510_update_poll();
      continue;
    }

    /* Serial console. */
    int ch = uart_getc();
    if (ch >= 0) {
      if (ch == '\r' || ch == '\n') {
        if (line_len) {
          line[line_len] = '\0';
          uart_puts("\r\n");
          handle_command(line);
          line_len = 0;
          if (!dso510_update_active()) {
            uart_puts("> ");
          }
        }
      } else if (ch == '\b' || ch == 127) {
        if (line_len) {
          line_len--;
          uart_puts("\b \b");
        }
      } else if (ch >= 32 && ch < 127) {
        if (line_len < sizeof(line) - 1u) {
          line[line_len++] = (char)ch;
          uart_putc((char)ch);
        }
      }
    }

    /* 10 ms housekeeping: keys, LCD status, DAC fallback. */
    if (now - last_key_ms >= 10u) {
      last_key_ms = now;
      int key = keys_scan();
      if (key) {
        g_last_key = key;
        g_ui_dirty = 1;
        held_key = key;
        held_since = now;
        uart_printf("\r\nKEY %d  (t=%lu ms)\r\n> ", key, (unsigned long)now);
        if (key == 1) {
          uart_puts("K1 pressed -> power off\r\n");
          power_off();
        }
      }

      /* Holding any key except K1 for 3 s resets the MCU.  Hold the IAP/OK
       * button through the reset to keep the bootloader in IAP. */
      if (held_key && key_is_down(held_key)) {
        if (held_key != 1 && (now - held_since) >= 3000u) {
          uart_puts("\r\nLong press -> reset\r\n");
          delay_ms(50);
          system_reset();
        }
      } else {
        held_key = 0;
      }

      if (g_dma_ok < 0) {
        if (now >= 100u) {
          g_dma_ok = dac_dma_running();
          g_ui_dirty = 1;
          uart_printf("\r\nDMA2 C3  : %s\r\n> ",
                      g_dma_ok ? "running" : "not running");
          if (!g_dma_ok) {
            uart_puts("falling back to software DAC updates\r\n> ");
            dac_software_step();
          }
        }
      } else if (!g_dma_ok) {
        dac_software_step();
      }

    }

    if (g_ui_dirty || (now - last_ui_ms) >= 1000u) {
      last_ui_ms = now;
      g_ui_dirty = 0;
      draw_ui();
      gui_flush();
    }
  }
}
