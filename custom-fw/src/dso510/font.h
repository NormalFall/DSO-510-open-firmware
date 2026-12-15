#ifndef DSO510_FONT_H
#define DSO510_FONT_H

#include <stdint.h>

/* A fixed-cell bitmap face, indexed by the byte value of the character.
 *
 * `bitmap` holds 256 glyphs of `width` columns x `height` rows, stored column
 * major: glyph g starts at `bitmap + g * width * stride`, column x is
 * `bitmap[g * width * stride + x * stride .. + stride - 1]` and bit r of
 * column byte n is the pixel at row 8*n + r (row 0 = top).  `width` is also
 * the horizontal advance, `height` the line height. */
typedef struct {
  const uint8_t *bitmap;
  uint8_t width;
  uint8_t height;
  uint8_t stride;
} gui_font_t;

/* Spleen 5x8: 5x8 cell, 8 px line height - the default face. */
extern const gui_font_t gui_font_small;
/* Spleen 8x16: 8x16 cell - headers and large values. */
extern const gui_font_t gui_font_big;

#endif /* DSO510_FONT_H */
