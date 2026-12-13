#ifndef DSO510_GUI_H
#define DSO510_GUI_H

#include <stdint.h>

#define GUI_WIDTH  320
#define GUI_HEIGHT 240

void gui_init(void);
void gui_clear(uint16_t color);
void gui_pixel(int x, int y, uint16_t color);
void gui_fill_rect(int x, int y, int w, int h, uint16_t color);
void gui_frame(int x, int y, int w, int h, uint16_t color);
void gui_char(int x, int y, char c, uint16_t fg, uint16_t bg, uint8_t scale);
void gui_text(int x, int y, const char *s, uint16_t fg, uint16_t bg,
              uint8_t scale);
void gui_printf(int x, int y, uint16_t fg, uint16_t bg, uint8_t scale,
                const char *fmt, ...);
void gui_bar(int x, int y, int w, int h, uint32_t value, uint32_t max,
             uint16_t fg, uint16_t bg);
/* Plot `count` samples scaled into [lo, hi] (any unit: mV or raw counts). */
void gui_plot(int x, int y, int w, int h, const int16_t *buf, uint32_t count,
              int16_t lo, int16_t hi, uint16_t fg, uint16_t bg);
void gui_flush(void);
int gui_text_width(const char *s, uint8_t scale);

/* Read-only framebuffer access for the `shot` console command.  The buffer is
 * only stable while the caller holds the ui lock (the gui task draws under
 * it). */
const uint16_t *gui_framebuffer(void);

#endif /* DSO510_GUI_H */
