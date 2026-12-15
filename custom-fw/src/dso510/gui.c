/*
 * Small drawing library for the DSO-510 320x240 ST7789 panel.
 *
 * The GUI keeps a full 16-bit framebuffer in SRAM.  All drawing is clipped
 * to the panel and cheap: rectangles become runs of pixels, glyphs are
 * painted row by row as alternating foreground/background runs, and the
 * rounded-box corners are a handful of spans per row.  gui_flush() pushes the
 * whole buffer to the XMC 8080 bus.
 *
 * Fonts: Spleen 5x8 (gui_font_small, the default) and Spleen 8x16
 * (gui_font_big), both scaled by 1..4.  See font.h for the glyph layout.
 */

#include "dso510.h"
#include "font.h"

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

/* ------------------------------------------------------------------ */
/* Rounded boxes                                                      */
/* ------------------------------------------------------------------ */

static int clamp_radius(int r, int w, int h)
{
  int limit = (w < h ? w : h) / 2;
  if (r > limit) {
    r = limit;
  }
  if (r < 0) {
    r = 0;
  }
  return r;
}

/* Number of pixels to skip at the left (and right) edge of row `dy` of a
 * corner arc: the first pixel whose centre lies inside the circle.  dy = 0 is
 * the outermost row.  Integer only, centre-sampled, so the arc stays crisp
 * and symmetric. */
static int corner_inset(int r, int dy)
{
  const int yy = 2 * (r - dy) - 1; /* vertical distance to the centre, x2 */
  const int rr = 4 * r * r;        /* radius^2, x2 */
  int i = 0;

  while (i < r) {
    const int xx = 2 * (r - i) - 1; /* horizontal distance, x2 */
    if (xx * xx + yy * yy <= rr) {
      break;
    }
    i++;
  }
  return i;
}

void gui_fill_round_rect(int x, int y, int w, int h, int r, uint16_t color)
{
  if (w <= 0 || h <= 0) {
    return;
  }
  r = clamp_radius(r, w, h);
  if (r == 0) {
    gui_fill_rect(x, y, w, h, color);
    return;
  }

  /* Straight part, then one span per corner row (mirrored top/bottom). */
  gui_fill_rect(x, y + r, w, h - 2 * r, color);
  for (int dy = 0; dy < r; dy++) {
    const int inset = corner_inset(r, dy);
    const int len = w - 2 * inset;
    if (len <= 0) {
      continue;
    }
    gui_fill_rect(x + inset, y + dy, len, 1, color);
    gui_fill_rect(x + inset, y + h - 1 - dy, len, 1, color);
  }
}

void gui_round_frame_thick(int x, int y, int w, int h, int r, int t,
                           uint16_t color)
{
  if (w <= 0 || h <= 0 || t <= 0) {
    return;
  }
  r = clamp_radius(r, w, h);
  if (2 * t >= w || 2 * t >= h) {
    gui_fill_round_rect(x, y, w, h, r, color);
    return;
  }

  for (int row = 0; row < h; row++) {
    const int dy = (row < h - 1 - row) ? row : h - 1 - row;
    const int inset = (dy < r) ? corner_inset(r, dy) : 0;
    const int ox0 = x + inset;
    const int ox1 = x + w - 1 - inset;

    if (row < t || row >= h - t) {
      /* Top/bottom band: the arc rows are solid. */
      gui_fill_rect(ox0, y + row, ox1 - ox0 + 1, 1, color);
      continue;
    }
    /* Side bands follow the same arc as the fill, so the stroke keeps its
     * width around the corner. */
    gui_fill_rect(ox0, y + row, t, 1, color);
    gui_fill_rect(ox1 - t + 1, y + row, t, 1, color);
  }
}

void gui_round_frame(int x, int y, int w, int h, int r, uint16_t color)
{
  gui_round_frame_thick(x, y, w, h, r, 1, color);
}

void gui_round_rect(int x, int y, int w, int h, int r, uint16_t border,
                    uint16_t fill)
{
  gui_fill_round_rect(x, y, w, h, r, fill);
  gui_round_frame(x, y, w, h, r, border);
}

/* ------------------------------------------------------------------ */
/* Text                                                              */
/* ------------------------------------------------------------------ */

void gui_char_font(int x, int y, char c, uint16_t fg, uint16_t bg,
                   uint8_t scale, const gui_font_t *font)
{
  if (font == 0) {
    font = &gui_font_small;
  }
  if (scale == 0) {
    scale = 1;
  }

  const uint8_t *glyph = &font->bitmap[(uint8_t)c * font->width * font->stride];

  for (int row = 0; row < font->height; row++) {
    const uint8_t bit = (uint8_t)(1u << (row & 7u));
    const uint8_t *col = glyph + (row >> 3);
    uint32_t mask = 0;

    for (int i = 0; i < font->width; i++) {
      if ((*col & bit) != 0u) {
        mask |= 1u << i;
      }
      col += font->stride;
    }

    /* One span per run of equal pixels keeps the fill calls down to a few
     * per glyph row instead of one per pixel. */
    int run_start = 0;
    int run = (int)(mask & 1u);
    for (int i = 1; i <= font->width; i++) {
      const int next = (i < font->width) ? (int)((mask >> i) & 1u) : -1;
      if (next != run) {
        gui_fill_rect(x + run_start * scale, y + row * scale,
                      (i - run_start) * scale, scale, run ? fg : bg);
        run_start = i;
        run = next;
      }
    }
  }
}

void gui_char(int x, int y, char c, uint16_t fg, uint16_t bg, uint8_t scale)
{
  gui_char_font(x, y, c, fg, bg, scale, &gui_font_small);
}

void gui_text_font(int x, int y, const char *s, uint16_t fg, uint16_t bg,
                   uint8_t scale, const gui_font_t *font)
{
  if (s == 0) {
    return;
  }
  if (font == 0) {
    font = &gui_font_small;
  }
  if (scale == 0) {
    scale = 1;
  }

  const int advance = (int)font->width * scale;
  const int line = (int)font->height * scale;
  int cx = x;
  int cy = y;

  while (*s) {
    char c = *s++;
    if (c == '\n') {
      cx = x;
      cy += line;
      continue;
    }
    if (c == '\r') {
      continue;
    }
    gui_char_font(cx, cy, c, fg, bg, scale, font);
    cx += advance;
  }
}

void gui_text(int x, int y, const char *s, uint16_t fg, uint16_t bg,
              uint8_t scale)
{
  gui_text_font(x, y, s, fg, bg, scale, &gui_font_small);
}

void gui_printf_font(int x, int y, uint16_t fg, uint16_t bg, uint8_t scale,
                     const gui_font_t *font, const char *fmt, ...)
{
  char buf[160];
  va_list ap;

  va_start(ap, fmt);
  vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);

  gui_text_font(x, y, buf, fg, bg, scale, font);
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

int gui_text_width_font(const char *s, uint8_t scale, const gui_font_t *font)
{
  if (s == 0) {
    return 0;
  }
  if (font == 0) {
    font = &gui_font_small;
  }
  if (scale == 0) {
    scale = 1;
  }
  return (int)strlen(s) * (int)font->width * scale;
}

int gui_text_width(const char *s, uint8_t scale)
{
  return gui_text_width_font(s, scale, &gui_font_small);
}

/* ------------------------------------------------------------------ */
/* Bars and plots                                                     */
/* ------------------------------------------------------------------ */

void gui_bar(int x, int y, int w, int h, uint32_t value, uint32_t max, int r,
             uint16_t fg, uint16_t bg)
{
  if (w <= 0 || h <= 0) {
    return;
  }
  gui_fill_round_rect(x, y, w, h, r, bg);
  if (max == 0 || value == 0) {
    return;
  }
  if (value > max) {
    value = max;
  }
  int fill = (int)(((uint64_t)value * (uint32_t)w) / max);
  if (fill <= 0) {
    return;
  }
  gui_fill_round_rect(x, y, fill, h, r, fg);
}

void gui_plot(int x, int y, int w, int h, int r, uint16_t frame,
              const int16_t *buf, uint32_t count, int16_t lo, int16_t hi,
              uint16_t fg, uint16_t bg)
{
  if (w <= 0 || h <= 0) {
    return;
  }
  r = clamp_radius(r, w, h);
  gui_fill_round_rect(x, y, w, h, r, bg);

  if (buf == 0 || count == 0 || h < 4) {
    /* Too small for a 1 px inset around the data: outline only. */
    gui_round_frame(x, y, w, h, r, frame);
    return;
  }
  if (hi <= lo) {
    hi = (int16_t)(lo + 1);
  }

  const int32_t span = (int32_t)hi - (int32_t)lo;
  const int32_t rows = (int32_t)h - 3; /* 1 px inset top and bottom */
  int prev_y = -1;

  for (int px = 0; px < w; px++) {
    /* Interior of the rounded box for this column: the corner rows whose arc
     * has not reached this column yet are skipped. */
    int inset = 1;
    if (r > 0) {
      int skip = 0;
      while (skip < r && corner_inset(r, skip) > px) {
        skip++;
      }
      inset += skip;
    }
    const int y_top = y + inset;
    const int y_bottom = y + h - 1 - inset;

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

    int y_hi = y + h - 2 - (int)(dhi * rows / span);
    int y_lo = y + h - 2 - (int)(dlo * rows / span);
    if (y_hi < y_top) y_hi = y_top;
    if (y_lo > y_bottom) y_lo = y_bottom;

    const int mid = (y_hi + y_lo) / 2;
    for (int py = y_hi; py <= y_lo; py++) {
      gui_pixel(x + px, py, fg);
    }
    if (prev_y >= 0) {
      /* Join the columns so a steep edge stays continuous. */
      int y0 = prev_y;
      int y1 = mid;
      if (y0 > y1) {
        int t = y0;
        y0 = y1;
        y1 = t;
      }
      if (y0 < y_top) y0 = y_top;
      if (y1 > y_bottom) y1 = y_bottom;
      for (int py = y0; py <= y1; py++) {
        gui_pixel(x + px, py, fg);
      }
    }
    prev_y = mid;
  }

  /* Outline last, so the data cannot scribble over it. */
  gui_round_frame(x, y, w, h, r, frame);
}

/* ------------------------------------------------------------------ */
/* Panel                                                             */
/* ------------------------------------------------------------------ */

void gui_flush(void)
{
  lcd_set_window(0, 0, GUI_WIDTH - 1, GUI_HEIGHT - 1);
  lcd_write_pixels(gui_fb, (uint32_t)GUI_WIDTH * GUI_HEIGHT);
}

const uint16_t *gui_framebuffer(void)
{
  return gui_fb;
}
