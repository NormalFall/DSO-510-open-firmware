/*
 * Dedicated USB streaming mode for the PC GUI.
 *
 * `usb on` (console command) switches the screen to APP_SCREEN_USB, starts
 * the scope preview and streams binary frames over USB CDC.  The PC GUI
 * (pc-gui/) sends ASCII commands back, so the console task owns both halves:
 * it parses one line per command and sends one frame per new capture.
 *
 * Any physical key leaves the page (and stops the preview); `usb off` from
 * the host does the same.  The page deliberately does not touch the test
 * pages or the status page state - it only changes ui->screen and the live
 * preview rate.
 *
 * Frame format (version 1), all little-endian:
 *
 *   0  A5 5A        magic
 *   2  01           version
 *   3  flags        bit0 = samples in mV, bit1 = trigger found
 *   4  count u16    number of samples
 *   6  rate  u32    actual sample rate (Hz)
 *  10  trig  u32    trigger sample index (0 = none)
 *  14  min   i16    capture minimum, published unit
 *  16  max   i16    capture maximum, published unit
 *  18  span  i16    full-scale span, published unit
 *  20  seq   u32    capture sequence (monotonic)
 *  24  i16[count]   samples
 *
 * The host->device side is plain text, one command per line (`\r` or `\n`):
 *   usb off | run on/off | single | count <n> | rate <hz> | fps <n>
 *   trig off|rising|falling | triglevel <n> | coupling ac|dc | range <0..9>
 *   gen on|off | <wave> [hz] [mVpp] [duty] | freq <hz> | amp <mv> | duty <pct>
 *   status | ping
 *
 * Text replies start with '#': `# usbscope 1`, `# state ...`, `# gen ...`,
 * `# ok <cmd>` or `# err <why>`.  They are interleaved with the binary frames
 * but never split one, so the PC parser can resynchronise on the magic.
 */

#include "FreeRTOS.h"
#include "task.h"

#include "dso510.h"
#include "gui.h"
#include "siggen.h"
#include "input.h"
#include "usb_serial.h"
#include "dso510_rtos.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define USB_PROTO_VERSION 1u
#define USB_FRAME_MAGIC0  0xA5u
#define USB_FRAME_MAGIC1  0x5Au
#define USB_FRAME_HEADER  24u
#define USB_CMD_MAX       96u
#define USB_FPS_DEFAULT   30u
#define USB_FPS_MAX       APP_SCOPE_LIVE_MAX_HZ
#define USB_RATE_MIN      100u
#define USB_RATE_MAX      1000000u
#define USB_COUNT_MIN     16u

/* Console-task state (only app_usb_poll/enter/exit touch it). */
static volatile int s_active;
static volatile int s_run;
static volatile int s_single;
static volatile uint32_t s_fps = USB_FPS_DEFAULT;
static volatile uint32_t s_frames;
static volatile uint32_t s_dropped;
static volatile uint32_t s_cmds;
static volatile uint32_t s_last_frame_ms;
/* millis() of the first frame skipped because the host stopped draining the
 * TX ring, 0 while frames fit.  See the host-stall exit in app_usb_poll(). */
static uint32_t s_tx_full_ms;
static volatile uint32_t s_prev_live_hz;
static uint32_t s_prev_count;
static uint32_t s_prev_rate;
static uint32_t s_last_seq;
static uint32_t s_count = 512u;
static uint32_t s_rate = 100000u;
static int s_host_seen;
static uint32_t s_host_lost_ms;
static char s_cmd[USB_CMD_MAX];
static unsigned s_cmd_len;

/* One capture snapshot; the console task is the only caller (same pattern as
 * s_view in main.c, where a scope_view_t is too large for this stack). */
static scope_view_t s_view;

/* ------------------------------------------------------------------ */
/* Little helpers                                                     */
/* ------------------------------------------------------------------ */
static char *next_word(char **pp)
{
  char *p = *pp;
  while (*p == ' ' || *p == '\t') {
    p++;
  }
  if (*p == '\0') {
    *pp = p;
    return NULL;
  }
  char *start = p;
  while (*p != '\0' && *p != ' ' && *p != '\t') {
    p++;
  }
  if (*p != '\0') {
    *p++ = '\0';
  }
  *pp = p;
  return start;
}

static int parse_u32(const char *text, uint32_t *out)
{
  if (text == NULL || *text == '\0') {
    return 0;
  }
  char *end = NULL;
  unsigned long v = strtoul(text, &end, 0);
  if (end == text) {
    return 0;
  }
  while (*end == ' ' || *end == '\t') {
    end++;
  }
  if (*end != '\0') {
    return 0;
  }
  *out = (uint32_t)v;
  return 1;
}

static const char *unit_name(void)
{
  return dso510_cal_valid() ? "mV" : "counts";
}

static const char *trig_name(int enabled, dso510_trigger_edge_t edge)
{
  if (!enabled) {
    return "off";
  }
  return edge == DSO510_TRIG_FALLING ? "falling" : "rising";
}

/* ------------------------------------------------------------------ */
/* State report (text lines for the host)                             */
/* ------------------------------------------------------------------ */
void app_usb_report(void)
{
  int enabled;
  dso510_trigger_edge_t edge;
  int16_t level;
  app_scope_trigger(&enabled, &edge, &level);

  uint32_t live_count;
  uint32_t live_rate;
  app_scope_live_config_get(&live_count, &live_rate);

  uart_printf("# state count=%lu rate=%lu unit=%s trig=%s level=%d "
              "coupling=%s range=%d fps=%lu run=%d frames=%lu dropped=%lu\r\n",
              (unsigned long)live_count, (unsigned long)live_rate,
              unit_name(), trig_name(enabled, edge), (int)level,
              dso510_scope_coupling_name(dso510_scope_coupling()),
              frontend_range(), (unsigned long)s_fps, s_run ? 1 : 0,
              (unsigned long)s_frames, (unsigned long)s_dropped);

  siggen_state_t gen;
  siggen_snapshot(&gen);
  uart_printf("# gen running=%d wave=%s hz=%lu mv=%lu duty=%lu dma=%d\r\n",
              gen.running ? 1 : 0, siggen_wave_name(gen.wave),
              (unsigned long)gen.hz, (unsigned long)gen.mv,
              (unsigned long)gen.duty, gen.dma);
}

static void usb_banner(void)
{
  uart_printf("# usbscope %u proto=%u\r\n", s_active ? 1u : 0u,
              USB_PROTO_VERSION);
  if (s_active) {
    app_usb_report();
  }
}

/* ------------------------------------------------------------------ */
/* Frames                                                             */
/* ------------------------------------------------------------------ */
static void put_u16(uint8_t *p, uint16_t v)
{
  p[0] = (uint8_t)(v & 0xFFu);
  p[1] = (uint8_t)(v >> 8);
}

static void put_u32(uint8_t *p, uint32_t v)
{
  p[0] = (uint8_t)(v & 0xFFu);
  p[1] = (uint8_t)((v >> 8) & 0xFFu);
  p[2] = (uint8_t)((v >> 16) & 0xFFu);
  p[3] = (uint8_t)(v >> 24);
}

static void usb_send_frame(const scope_view_t *view)
{
  if (view == NULL || !view->valid || view->count == 0u) {
    return;
  }
  if (!usb_serial_connected()) {
    return;
  }

  /* Queue the frame whole or not at all: a partial frame would only make the
   * host resynchronise on the next magic.  A full ring means the host stopped
   * reading (a closed port keeps the CDC device configured), so drop the
   * frame and let app_usb_poll() leave the page if it stays that way. */
  uint32_t need = USB_FRAME_HEADER + view->count * sizeof(int16_t);
  if (usb_serial_tx_space() < need) {
    s_dropped++;
    if (s_tx_full_ms == 0u) {
      s_tx_full_ms = millis();
    }
    return;
  }
  s_tx_full_ms = 0u;

  uint8_t header[USB_FRAME_HEADER];
  header[0] = USB_FRAME_MAGIC0;
  header[1] = USB_FRAME_MAGIC1;
  header[2] = USB_PROTO_VERSION;
  header[3] = (uint8_t)((view->mv ? 0x01u : 0u) |
                        (view->trigger != 0u ? 0x02u : 0u));
  put_u16(&header[4], (uint16_t)view->count);
  put_u32(&header[6], view->rate);
  put_u32(&header[10], view->trigger);
  put_u16(&header[14], (uint16_t)view->min);
  put_u16(&header[16], (uint16_t)view->max);
  put_u16(&header[18], (uint16_t)view->span);
  put_u32(&header[20], view->seq);

  usb_serial_write(header, sizeof(header));
  /* Cortex-M is little-endian, so the int16_t payload is already in wire
   * order. */
  usb_serial_write(view->data, view->count * sizeof(int16_t));

  s_frames++;
  s_last_frame_ms = millis();
}

/* ------------------------------------------------------------------ */
/* Command handling                                                   */
/* ------------------------------------------------------------------ */
static void usb_set_run(int on)
{
  s_single = 0;
  s_run = on ? 1 : 0;
  app_scope_live_set(s_run ? s_fps : 0u);
  uart_printf("# ok run=%d\r\n", s_run);
}

static void usb_set_single(void)
{
  s_single = 1;
  s_run = 1;
  /* Wake the scope task even when the continuous stream was paused. */
  app_scope_live_set(s_fps);
  uart_puts("# ok single\r\n");
}

static void usb_set_count(uint32_t count)
{
  if (count < USB_COUNT_MIN) {
    count = USB_COUNT_MIN;
  }
  if (count > APP_SCOPE_MAX_SAMPLES) {
    count = APP_SCOPE_MAX_SAMPLES;
  }
  s_count = count;
  app_scope_live_config(s_count, s_rate);
  uart_printf("# ok count=%lu\r\n", (unsigned long)s_count);
}

static void usb_set_rate(uint32_t rate)
{
  if (rate < USB_RATE_MIN) {
    rate = USB_RATE_MIN;
  }
  if (rate > USB_RATE_MAX) {
    rate = USB_RATE_MAX;
  }
  s_rate = rate;
  app_scope_live_config(s_count, s_rate);
  uart_printf("# ok rate=%lu\r\n", (unsigned long)s_rate);
}

static void usb_set_fps(uint32_t fps)
{
  if (fps < 1u) {
    fps = 1u;
  }
  if (fps > USB_FPS_MAX) {
    fps = USB_FPS_MAX;
  }
  s_fps = fps;
  if (s_run) {
    app_scope_live_set(s_fps);
  }
  uart_printf("# ok fps=%lu\r\n", (unsigned long)s_fps);
}

static void usb_set_trig(const char *mode)
{
  int enabled = 1;
  dso510_trigger_edge_t edge = DSO510_TRIG_RISING;

  if (mode == NULL || strcmp(mode, "off") == 0) {
    enabled = 0;
  } else if (strcmp(mode, "rising") == 0) {
    edge = DSO510_TRIG_RISING;
  } else if (strcmp(mode, "falling") == 0) {
    edge = DSO510_TRIG_FALLING;
  } else {
    uart_printf("# err trig=%s\r\n", mode);
    return;
  }
  app_scope_set_trigger(enabled, edge);
  uart_printf("# ok trig=%s\r\n", trig_name(enabled, edge));
}

static void usb_set_triglevel(int32_t level)
{
  if (level < -32768) {
    level = -32768;
  }
  if (level > 32767) {
    level = 32767;
  }
  app_scope_set_trigger_level((int16_t)level);
  uart_printf("# ok triglevel=%ld\r\n", (long)level);
}

static void usb_set_coupling(const char *mode)
{
  if (mode != NULL && strcmp(mode, "dc") == 0) {
    dso510_scope_set_coupling(DSO510_COUPLING_DC);
  } else if (mode != NULL && strcmp(mode, "ac") == 0) {
    dso510_scope_set_coupling(DSO510_COUPLING_AC);
  } else {
    uart_puts("# err coupling=ac|dc\r\n");
    return;
  }
  uart_printf("# ok coupling=%s\r\n",
              dso510_scope_coupling_name(dso510_scope_coupling()));
}

static void usb_set_range(uint32_t range)
{
  if (range > 9u) {
    range = 9u;
  }
  frontend_set_range((int)range);
  uart_printf("# ok range=%d\r\n", frontend_range());
}

/* `gen on|off` or `<wave> [hz] [mVpp] [duty]` (the wave form starts the
 * generator exactly like the console `siggen` command). */
static void usb_gen_command(char *first, char *arg1, char *arg2, char *arg3,
                            char *arg4)
{
  if (arg1 == NULL) {
    app_usb_report();
    return;
  }
  if (strcmp(arg1, "on") == 0) {
    siggen_start();
    uart_puts("# ok gen=on\r\n");
    app_usb_report();
    return;
  }
  if (strcmp(arg1, "off") == 0) {
    siggen_stop();
    uart_puts("# ok gen=off\r\n");
    app_usb_report();
    return;
  }

  /* `first` is the command word; for `gen sine ...` the wave is in arg1. */
  const char *wave_text = (first != NULL && strcmp(first, "gen") == 0)
                              ? arg1
                              : first;
  char *hz_text = (first != NULL && strcmp(first, "gen") == 0) ? arg2 : arg1;
  char *mv_text = (first != NULL && strcmp(first, "gen") == 0) ? arg3 : arg2;
  char *duty_text = (first != NULL && strcmp(first, "gen") == 0) ? arg4 : arg3;

  siggen_wave_t wave;
  if (!siggen_wave_from_name(wave_text, &wave)) {
    uart_printf("# err wave=%s\r\n", wave_text);
    return;
  }

  uint32_t value;
  siggen_set_wave(wave);
  if (hz_text != NULL && parse_u32(hz_text, &value)) {
    siggen_set_frequency(value);
  }
  if (mv_text != NULL && parse_u32(mv_text, &value)) {
    siggen_set_amplitude(value);
  }
  if (duty_text != NULL && parse_u32(duty_text, &value)) {
    siggen_set_duty(value);
  }
  siggen_start();
  uart_printf("# ok gen=%s\r\n", siggen_wave_name(wave));
  app_usb_report();
}

static void usb_handle_line(char *line)
{
  s_cmds++;

  char *p = line;
  char *cmd = next_word(&p);
  if (cmd == NULL) {
    return;
  }

  if (strcmp(cmd, "ping") == 0) {
    uart_puts("# pong\r\n");
    return;
  }
  if (strcmp(cmd, "status") == 0) {
    app_usb_report();
    return;
  }
  if (strcmp(cmd, "usb") == 0) {
    char *arg = next_word(&p);
    if (arg != NULL && strcmp(arg, "off") == 0) {
      app_usb_exit("host");
    } else if (arg != NULL && strcmp(arg, "on") == 0) {
      uart_puts("# ok usb=on\r\n");
      app_usb_report();
    } else if (arg != NULL && strcmp(arg, "status") == 0) {
      app_usb_report();
    } else {
      uart_puts("# err usb=on|off|status\r\n");
    }
    return;
  }
  if (strcmp(cmd, "run") == 0) {
    char *arg = next_word(&p);
    usb_set_run(arg == NULL || strcmp(arg, "on") == 0 ||
                strcmp(arg, "1") == 0);
    return;
  }
  if (strcmp(cmd, "stop") == 0) {
    usb_set_run(0);
    return;
  }
  if (strcmp(cmd, "single") == 0) {
    usb_set_single();
    return;
  }
  if (strcmp(cmd, "count") == 0) {
    uint32_t v;
    if (parse_u32(next_word(&p), &v)) {
      usb_set_count(v);
    } else {
      uart_puts("# err count=<n>\r\n");
    }
    return;
  }
  if (strcmp(cmd, "rate") == 0) {
    uint32_t v;
    if (parse_u32(next_word(&p), &v)) {
      usb_set_rate(v);
    } else {
      uart_puts("# err rate=<hz>\r\n");
    }
    return;
  }
  if (strcmp(cmd, "fps") == 0) {
    uint32_t v;
    if (parse_u32(next_word(&p), &v)) {
      usb_set_fps(v);
    } else {
      uart_puts("# err fps=<n>\r\n");
    }
    return;
  }
  if (strcmp(cmd, "trig") == 0) {
    usb_set_trig(next_word(&p));
    return;
  }
  if (strcmp(cmd, "triglevel") == 0) {
    char *arg = next_word(&p);
    if (arg != NULL) {
      usb_set_triglevel(strtol(arg, NULL, 0));
    } else {
      uart_puts("# err triglevel=<n>\r\n");
    }
    return;
  }
  if (strcmp(cmd, "coupling") == 0) {
    usb_set_coupling(next_word(&p));
    return;
  }
  if (strcmp(cmd, "range") == 0) {
    uint32_t v;
    if (parse_u32(next_word(&p), &v)) {
      usb_set_range(v);
    } else {
      uart_puts("# err range=<0..9>\r\n");
    }
    return;
  }
  if (strcmp(cmd, "freq") == 0 || strcmp(cmd, "amp") == 0 ||
      strcmp(cmd, "duty") == 0 || strcmp(cmd, "wave") == 0) {
    char *arg = next_word(&p);
    uint32_t v;
    if (arg == NULL) {
      uart_puts("# err value\n");
      return;
    }
    if (strcmp(cmd, "wave") == 0) {
      siggen_wave_t wave;
      if (!siggen_wave_from_name(arg, &wave)) {
        uart_printf("# err wave=%s\r\n", arg);
        return;
      }
      siggen_set_wave(wave);
      uart_printf("# ok wave=%s\r\n", siggen_wave_name(wave));
    } else if (parse_u32(arg, &v)) {
      if (strcmp(cmd, "freq") == 0) {
        siggen_set_frequency(v);
      } else if (strcmp(cmd, "amp") == 0) {
        siggen_set_amplitude(v);
      } else {
        siggen_set_duty(v);
      }
      uart_printf("# ok %s=%lu\r\n", cmd, (unsigned long)v);
    } else {
      uart_printf("# err %s=<n>\r\n", cmd);
      return;
    }
    return;
  }

  /* Any other word is a waveform name (`sine 1000 2900 50`) or `gen <wave>`. */
  {
    char *a1 = next_word(&p);
    char *a2 = next_word(&p);
    char *a3 = next_word(&p);
    char *a4 = next_word(&p);
    usb_gen_command(cmd, a1, a2, a3, a4);
  }
}

/* ------------------------------------------------------------------ */
/* Mode entry / exit                                                  */
/* ------------------------------------------------------------------ */
void app_usb_enter(void)
{
  if (s_active) {
    app_usb_report();
    return;
  }

  /* A USB stream is a scope page, not a test page. */
  if (app_test_active()) {
    app_test_exit();
  }
  input_flush();

  s_prev_live_hz = app_scope_live_hz();
  app_scope_live_config_get(&s_prev_count, &s_prev_rate);
  s_active = 1;
  s_run = 1;
  s_single = 0;
  s_fps = USB_FPS_DEFAULT;
  s_frames = 0;
  s_dropped = 0;
  s_cmds = 0;
  s_last_frame_ms = millis();
  s_tx_full_ms = 0u;
  s_count = 512u;
  s_rate = 100000u;
  s_host_seen = usb_serial_connected();
  s_host_lost_ms = 0;
  s_cmd_len = 0;

  /* Switch the page first: the scope task checks the visible page when it
   * wakes, so starting the preview before this would publish a status-page
   * capture into the USB stream. */
  ui_state_t *ui = app_ui_lock();
  ui->screen = APP_SCREEN_USB;
  app_ui_unlock();

  app_scope_live_config(s_count, s_rate);
  app_scope_live_set(s_fps);
  s_last_seq = app_scope_seq();

  usb_serial_flush_tx();
  usb_banner();
  uart_puts("\r\nUSB scope mode: PC GUI connected; any key exits\r\n");
  app_ui_refresh();
}

void app_usb_exit(const char *reason)
{
  if (!s_active) {
    return;
  }

  s_active = 0;
  s_run = 0;
  s_single = 0;
  s_tx_full_ms = 0u;
  input_flush();

  ui_state_t *ui = app_ui_lock();
  ui->screen = APP_SCREEN_STATUS;
  app_ui_unlock();

  app_scope_live_config(s_prev_count, s_prev_rate);
  app_scope_live_set(s_prev_live_hz);

  uart_printf("\r\n# usbscope 0 reason=%s\r\n> ", reason ? reason : "off");
  app_ui_refresh();
}

void app_usb_exit_key(int key)
{
  char reason[24];
  (void)snprintf(reason, sizeof(reason), "key %s", key_name(key));
  app_usb_exit(reason);
}

int app_usb_active(void)
{
  return s_active;
}

int app_usb_streaming(void)
{
  return s_active && s_run;
}

/* ------------------------------------------------------------------ */
/* Console-task poll                                                  */
/* ------------------------------------------------------------------ */
void app_usb_poll(void)
{
  if (!s_active) {
    return;
  }

  /* If the host disappeared after having been seen, leave after 2 s so the
   * scope cannot be stranded on the streaming page by a crashed GUI.  A closed
   * port does not deconfigure the CDC device, so the TX ring filling up is the
   * real symptom; usb_send_frame() records when it started dropping. */
  if (usb_serial_connected()) {
    s_host_seen = 1;
    s_host_lost_ms = 0;
  } else if (s_host_seen) {
    if (s_host_lost_ms == 0u) {
      s_host_lost_ms = millis();
    } else if ((uint32_t)(millis() - s_host_lost_ms) > 2000u) {
      app_usb_exit("host gone");
      return;
    }
  }

  if (s_tx_full_ms != 0u &&
      (uint32_t)(millis() - s_tx_full_ms) > 2000u) {
    app_usb_exit("host stalled");
    return;
  }

  /* Host commands: one text line at a time.  They share the console ring with
   * the USART console, so `usb` mode still works over either transport. */
  int ch;
  while ((ch = uart_getc()) >= 0) {
    if (ch == '\r' || ch == '\n') {
      if (s_cmd_len > 0u) {
        s_cmd[s_cmd_len] = '\0';
        s_cmd_len = 0;
        usb_handle_line(s_cmd);
        if (!s_active) {
          return;
        }
      }
    } else if (ch == '\b' || ch == 127) {
      if (s_cmd_len > 0u) {
        s_cmd_len--;
      }
    } else if (ch >= 32 && ch < 127) {
      if (s_cmd_len < sizeof(s_cmd) - 1u) {
        s_cmd[s_cmd_len++] = (char)ch;
      }
    }
  }

  /* One frame per new capture; the scope task keeps the stream paced. */
  uint32_t seq = app_scope_seq();
  if (seq == s_last_seq) {
    return;
  }
  s_last_seq = seq;
  if (!s_run) {
    return;
  }

  app_scope_view(&s_view);
  usb_send_frame(&s_view);

  if (s_single) {
    s_single = 0;
    s_run = 0;
    app_scope_live_set(0u);
    uart_puts("# ok single=done\r\n");
  }
}

/* ------------------------------------------------------------------ */
/* Screen drawing (gui task)                                          */
/* ------------------------------------------------------------------ */
void app_usb_draw(const ui_state_t *ui)
{
  const uint16_t bg = 0x0000;
  const uint16_t label = 0x8410;
  const uint16_t value = 0xFFFF;
  const uint16_t accent = 0xFFE0;
  const uint16_t good = 0x07E0;
  const uint16_t bad = 0xF800;
  const uint16_t link = 0x07FF;

  const int online = usb_serial_connected();
  uint32_t live_count;
  uint32_t live_rate;
  app_scope_live_config_get(&live_count, &live_rate);
  gui_text_font(8, 30, "PC SCOPE", link, bg, 1, &gui_font_big);
  gui_text_font(116, 30, s_run ? "STREAM" : "PAUSED",
                s_run ? good : accent, bg, 1, &gui_font_big);
  gui_printf(230, 34, online ? good : bad, bg, 1,
             online ? "USB link" : "no USB");

  gui_printf(8, 54, label, bg, 1,
             "rate %lu Hz  n=%lu  %s  fps %lu", (unsigned long)live_rate,
             (unsigned long)live_count, ui->scope.mv ? "mV" : "cnt",
             (unsigned long)(s_fps ? s_fps : 0u));
  gui_printf(8, 66, value, bg, 1, "frames %lu cmds %lu drop %lu last %lu ms",
             (unsigned long)s_frames, (unsigned long)s_cmds,
             (unsigned long)s_dropped,
             (unsigned long)(millis() - s_last_frame_ms));

  int enabled;
  dso510_trigger_edge_t edge;
  int16_t level;
  app_scope_trigger(&enabled, &edge, &level);
  gui_printf(8, 78, value, bg, 1, "trigger %s @ %d  idx %lu  min/max %d/%d",
             trig_name(enabled, edge), (int)level,
             (unsigned long)ui->scope.trigger, ui->scope.min, ui->scope.max);

  siggen_state_t gen;
  siggen_snapshot(&gen);
  gui_printf(8, 90, gen.running ? good : label, bg, 1,
             "gen %s %s %lu Hz %lu mVpp %lu%%",
             gen.running ? "on" : "off", siggen_wave_name(gen.wave),
             (unsigned long)gen.hz, (unsigned long)gen.mv,
             (unsigned long)gen.duty);

  gui_text(8, 104, "Press ANY key to exit USB mode", accent, bg, 1);

  const int py = 118;
  const int ph = 240 - py - 4;
  const int16_t span = ui->scope.span > 0 ? ui->scope.span : 255;
  const int16_t lo = ui->scope.mv ? (int16_t)(-(int32_t)span / 2) : 0;
  const int16_t hi = (int16_t)(lo + span);

  if (!ui->scope.valid) {
    gui_round_rect(2, py, 316, ph, 8, 0x4208, bg);
    gui_text(64, py + 44, "waiting for the first USB frame...", label, bg, 1);
  } else {
    gui_plot(2, py, 316, ph, 8, 0x4208, ui->scope.data, ui->scope.count, lo,
             hi, 0x07FF, bg);
  }
}
