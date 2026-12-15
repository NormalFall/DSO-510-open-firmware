/*
 * Host-side GUI sample renderer (see tools/gui_preview.py).
 *
 * Links against the real src/dso510/gui.c and font_spleen.c, draws a page that
 * exercises every primitive and dumps the 320x240 RGB565 framebuffer, so the
 * geometry and the fonts can be inspected as a PNG without the scope.
 */

#include <stdio.h>

#include "gui.h"

/* The panel driver is not linked on the host. */
void lcd_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
  (void)x0;
  (void)y0;
  (void)x1;
  (void)y1;
}

void lcd_write_pixels(const uint16_t *pixels, uint32_t count)
{
  (void)pixels;
  (void)count;
}

static int16_t wave[512];

static void draw(void)
{
  const uint16_t bg = 0x0000;
  const uint16_t label = 0x8410;
  const uint16_t value = 0xFFFF;
  const uint16_t accent = 0xFFE0;
  const uint16_t good = 0x07E0;

  gui_init();
  gui_clear(bg);

  /* header bar, big face */
  gui_round_rect(2, 2, 316, 22, 7, 0x0339, 0x001F);
  gui_text_font(10, 5, "DSO-510 PREVIEW", 0xFFFF, 0x001F, 1, &gui_font_big);
  gui_text(292, 9, "USB", good, 0x001F, 1);

  /* label + big value, the status page layout */
  gui_text(8, 34, "Uptime", label, bg, 1);
  gui_printf_font(80, 30, value, bg, 1, &gui_font_big, "%lu s", 1234UL);
  gui_text(8, 54, "Flash", label, bg, 1);
  gui_printf_font(80, 50, value, bg, 1, &gui_font_big, "%06lX", 0xEF4017UL);
  gui_text(8, 74, "Charger", label, bg, 1);
  gui_printf_font(80, 70, good, bg, 1, &gui_font_big, "%s", "yes");
  gui_text(8, 94, "Key", label, bg, 1);
  gui_printf_font(80, 90, accent, bg, 1, &gui_font_big, "%s", "RIGHT");

  /* scale 1..3 in the free right column */
  gui_text(200, 30, "scale 1", accent, bg, 1);
  gui_text(200, 40, "scale 2", accent, bg, 2);
  gui_text(200, 60, "S3", accent, bg, 3);

  /* small face, the printable ASCII range on three lines */
  gui_text(8, 110, "ABCDEFGHIJKLMNOPQRSTUVWXYZ 0123456789", value, bg, 1);
  gui_text(8, 119, "abcdefghijklmnopqrstuvwxyz !\"#$%&'()*+,-./:;<=>?@[\\]^_",
           value, bg, 1);
  gui_text(8, 128, "`{|}~  ~+-=/\\|[]{}<>  GHz mV kHz dB", value, bg, 1);

  /* rounded boxes: r = 0, 2, 5, capsule, and a thick outline */
  gui_round_rect(8, 146, 44, 18, 0, 0x4208, 0x18E3);
  gui_round_rect(58, 146, 44, 18, 2, 0x4208, 0x18E3);
  gui_round_rect(108, 146, 44, 18, 5, 0x4208, 0x18E3);
  gui_round_rect(158, 146, 60, 18, 9, good, 0x0320);
  gui_text(166, 151, "OK", value, 0x0320, 1);
  gui_round_frame_thick(228, 146, 48, 18, 6, 2, accent);

  /* bars, square and rounded */
  gui_bar(8, 172, 120, 8, 3, 4, 0, good, 0x2104);
  gui_bar(8, 184, 120, 8, 3, 4, 4, good, 0x2104);
  gui_bar(8, 196, 120, 8, 1, 4, 4, 0xF800, 0x2104);

  /* plot with a rounded frame */
  gui_plot(140, 172, 172, 60, 8, 0x4208, wave, 512, -3200, 3200, 0x07FF, bg);
}

int main(int argc, char **argv)
{
  const char *path = argc > 1 ? argv[1] : "gui-preview.raw";
  FILE *f;

  for (int i = 0; i < 512; i++) {
    const int ramp = (i % 128) < 64 ? 1 : -1;
    wave[i] = (int16_t)(3000 * ramp + 40 * ((i * 37) % 41 - 20));
  }

  draw();

  f = fopen(path, "wb");
  if (f == 0) {
    perror(path);
    return 1;
  }
  fwrite(gui_framebuffer(), 2, GUI_WIDTH * GUI_HEIGHT, f);
  fclose(f);
  return 0;
}
