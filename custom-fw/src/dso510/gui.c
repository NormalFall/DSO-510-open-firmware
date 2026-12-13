/*
 * Small text/UI library for the DSO-510 320x240 ST7789 panel.
 *
 * The GUI keeps a full 16-bit framebuffer in SRAM.  All drawing is clipped
 * and cheap; gui_flush() pushes the whole buffer to the XMC 8080 bus.
 * Font: classic 5x7 Adafruit-GFX font, scaled by 1..4.
 */

#include "dso510.h"
#include "font5x7.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static uint16_t gui_fb[GUI_WIDTH * GUI_HEIGHT];

void gui_init(void)
{
  gui_clear(0x0000);
}

void gui_clear(uint16_t color)
{
  for (uint32_t i = 0; i < (uint32_t)GUI_WIDTH * GUI_HEIGHT; i++) {
    gui_fb[i] = color;
  }
}

void gui_fill_rect(int x, int y, int w, int h, uint16_t color)
{
  if (w <= 0 || h <= 0) {
    return;
  }
  if (x < 0) {
    w += x;
    x = 0;
  }
  if (y < 0) {
    h += y;
    y = 0;
  }
  if (x + w > GUI_WIDTH) {
    w = GUI_WIDTH - x;
  }
  if (y + h > GUI_HEIGHT) {
    h = GUI_HEIGHT - y;
  }
  if (w <= 0 || h <= 0) {
    return;
  }

  for (int row = 0; row < h; row++) {
    uint16_t *p = &gui_fb[(y + row) * GUI_WIDTH + x];
    for (int col = 0; col < w; col++) {
      p[col] = color;
    }
  }
}

void gui_pixel(int x, int y, uint16_t color)
{
  if (x < 0 || y < 0 || x >= GUI_WIDTH || y >= GUI_HEIGHT) {
    return;
  }
  gui_fb[y * GUI_WIDTH + x] = color;
}

void gui_frame(int x, int y, int w, int h, uint16_t color)
{
  if (w <= 0 || h <= 0) {
    return;
  }
  gui_fill_rect(x, y, w, 1, color);
  gui_fill_rect(x, y + h - 1, w, 1, color);
  gui_fill_rect(x, y, 1, h, color);
  gui_fill_rect(x + w - 1, y, 1, h, color);
}

void gui_char(int x, int y, char c, uint16_t fg, uint16_t bg, uint8_t scale)
{
  if (scale == 0) {
    scale = 1;
  }
  const uint8_t *glyph = &dso510_font5x7[(uint8_t)c * 5u];

  for (int col = 0; col < 6; col++) {
    uint8_t bits = (col < 5) ? glyph[col] : 0u;
    for (int row = 0; row < 8; row++) {
      uint16_t color = (bits & (1u << row)) ? fg : bg;
      gui_fill_rect(x + col * scale, y + row * scale, scale, scale, color);
    }
  }
}

void gui_text(int x, int y, const char *s, uint16_t fg, uint16_t bg,
              uint8_t scale)
{
  if (s == 0) {
    return;
  }
  if (scale == 0) {
    scale = 1;
  }

  int cx = x;
  int cy = y;
  while (*s) {
    char c = *s++;
    if (c == '\n') {
      cx = x;
      cy += 8 * scale;
      continue;
    }
    if (c == '\r') {
      continue;
    }
    gui_char(cx, cy, c, fg, bg, scale);
    cx += 6 * scale;
  }
}

void gui_printf(int x, int y, uint16_t fg, uint16_t bg, uint8_t scale,
                const char *fmt, ...)
{
  char buf[160];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  gui_text(x, y, buf, fg, bg, scale);
}

int gui_text_width(const char *s, uint8_t scale)
{
  if (s == 0) {
    return 0;
  }
  if (scale == 0) {
    scale = 1;
  }
  return (int)strlen(s) * 6 * scale;
}

void gui_bar(int x, int y, int w, int h, uint32_t value, uint32_t max,
             uint16_t fg, uint16_t bg)
{
  if (w <= 0 || h <= 0) {
    return;
  }
  gui_fill_rect(x, y, w, h, bg);
  if (max == 0) {
    return;
  }
  if (value > max) {
    value = max;
  }
  int fill = (int)(((uint64_t)value * (uint32_t)w) / max);
  gui_fill_rect(x, y, fill, h, fg);
}

void gui_plot(int x, int y, int w, int h, const int16_t *buf, uint32_t count,
              int16_t lo, int16_t hi, uint16_t fg, uint16_t bg)
{
  if (w <= 0 || h <= 0) {
    return;
  }
  gui_fill_rect(x, y, w, h, bg);
  gui_frame(x, y, w, h, 0x4208);

  if (buf == 0 || count == 0) {
    return;
  }
  if (hi <= lo) {
    hi = (int16_t)(lo + 1);
  }

  const int32_t span = (int32_t)hi - (int32_t)lo;
  const int32_t rows = (int32_t)h - 1;

  int prev_y = -1;
  for (int px = 0; px < w; px++) {
    uint32_t i0 = (uint32_t)px * count / (uint32_t)w;
    uint32_t i1 = (uint32_t)(px + 1) * count / (uint32_t)w;
    if (i1 <= i0) {
      i1 = i0 + 1u;
    }
    if (i1 > count) {
      i1 = count;
    }

    int16_t vlo = buf[i0], vhi = buf[i0];
    for (uint32_t i = i0; i < i1; i++) {
      if (buf[i] < vlo) vlo = buf[i];
      if (buf[i] > vhi) vhi = buf[i];
    }

    int32_t dhi = (int32_t)vhi - (int32_t)lo;
    int32_t dlo = (int32_t)vlo - (int32_t)lo;
    if (dhi < 0) dhi = 0;
    if (dlo > span) dlo = span;

    int y_hi = y + h - 1 - (int)(dhi * rows / span);
    int y_lo = y + h - 1 - (int)(dlo * rows / span);
    if (y_hi < y + 1) y_hi = y + 1;
    if (y_lo > y + h - 2) y_lo = y + h - 2;

    for (int py = y_hi; py <= y_lo; py++) {
      gui_pixel(x + px, py, fg);
    }
    if (prev_y >= 0) {
      int y0 = prev_y;
      int y1 = (y_hi + y_lo) / 2;
      if (y0 > y1) {
        int t = y0;
        y0 = y1;
        y1 = t;
      }
      for (int py = y0; py <= y1; py++) {
        gui_pixel(x + px, py, fg);
      }
    }
    prev_y = (y_hi + y_lo) / 2;
  }
}

void gui_flush(void)
{
  lcd_set_window(0, 0, GUI_WIDTH - 1, GUI_HEIGHT - 1);
  lcd_write_pixels(gui_fb, (uint32_t)GUI_WIDTH * GUI_HEIGHT);
}

const uint16_t *gui_framebuffer(void)
{
  return gui_fb;
}
