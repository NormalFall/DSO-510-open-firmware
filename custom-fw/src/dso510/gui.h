#ifndef DSO510_GUI_H
#define DSO510_GUI_H

#include <stdint.h>

#include "font.h"

#define GUI_WIDTH  320
#define GUI_HEIGHT 240

void gui_init(void);
void gui_clear(uint16_t color);
void gui_pixel(int x, int y, uint16_t color);
void gui_fill_rect(int x, int y, int w, int h, uint16_t color);
void gui_frame(int x, int y, int w, int h, uint16_t color);

/* Rounded boxes.  `r` is the corner radius in pixels: 0 draws a plain
 * rectangle, a value >= min(w, h)/2 a capsule (radius, not diameter).
 * `gui_round_rect()` fills and outlines in one call; the corners of the fill
 * and of the outline use the same arc, so a 1 px outline stays 1 px. */
void gui_fill_round_rect(int x, int y, int w, int h, int r, uint16_t color);
void gui_round_frame(int x, int y, int w, int h, int r, uint16_t color);
void gui_round_frame_thick(int x, int y, int w, int h, int r, int t,
                           uint16_t color);
void gui_round_rect(int x, int y, int w, int h, int r, uint16_t border,
                    uint16_t fill);

/* Text.  `scale` multiplies the glyph cell (1..4); the cell is
 * gui_font_small (5x8) unless a `_font` variant names another face, e.g.
 * gui_font_big (8x16) for headers and large values.  Text is opaque: the
 * glyph cell is filled with `bg`, so `bg` must match what is underneath. */
void gui_char(int x, int y, char c, uint16_t fg, uint16_t bg, uint8_t scale);
void gui_text(int x, int y, const char *s, uint16_t fg, uint16_t bg,
              uint8_t scale);
void gui_printf(int x, int y, uint16_t fg, uint16_t bg, uint8_t scale,
                const char *fmt, ...);
void gui_char_font(int x, int y, char c, uint16_t fg, uint16_t bg,
                   uint8_t scale, const gui_font_t *font);
void gui_text_font(int x, int y, const char *s, uint16_t fg, uint16_t bg,
                   uint8_t scale, const gui_font_t *font);
void gui_printf_font(int x, int y, uint16_t fg, uint16_t bg, uint8_t scale,
                     const gui_font_t *font, const char *fmt, ...);
int gui_text_width(const char *s, uint8_t scale);
int gui_text_width_font(const char *s, uint8_t scale, const gui_font_t *font);

/* Rounded progress bar: `r` as above, the fill keeps the same corners. */
void gui_bar(int x, int y, int w, int h, uint32_t value, uint32_t max, int r,
             uint16_t fg, uint16_t bg);

/* Plot `count` samples scaled into [lo, hi] (any unit: mV or raw counts) into
 * a rounded box; the data is clipped to the interior, the 1 px outline is
 * drawn last (pass `frame` == bg for no outline). */
void gui_plot(int x, int y, int w, int h, int r, uint16_t frame,
              const int16_t *buf, uint32_t count, int16_t lo, int16_t hi,
              uint16_t fg, uint16_t bg);

void gui_flush(void);

/* Read-only framebuffer access for the `shot` console command.  The buffer is
 * only stable while the caller holds the ui lock (the gui task draws under
 * it). */
const uint16_t *gui_framebuffer(void);

#endif /* DSO510_GUI_H */
