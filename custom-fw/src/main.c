/*
 * DSO-510 custom firmware - RTOS console entry point.
 *
 * Board bring-up runs before the scheduler starts (exactly like the
 * bare-metal build); after that the firmware is split into FreeRTOS tasks:
 *
 *   console  prio 4  USB CDC / USART1 command line + in-app updater
 *   scope    prio 3  TMR4 + DMA1 channel 7 capture engine
 *   input    prio 2  key scan + debounce -> press/release events
 *   house    prio 2  battery sampling (ADC1)
 *   siggen   prio 2  DAC1/TMR6/DMA2 C3 supervision
 *   gui      prio 1  ST7789 framebuffer redraw
 *
 * The console is the only writer to the serial ports, so the other tasks post
 * events (keys) or state (scope results, GUI dirty flags) instead of printing.
 * The input service (src/input/) reports raw edges with timestamps; the hold
 * and long-press gestures below are console policy built on top of them.
 *
 * Console commands: help, info, flash, keys, key (fake input), lcd, siggen,
 * sine on|off, buzzer off, scope, usb (PC GUI streaming mode), battery, test,
 * selftest, tasks, off, iap hold, iapflag, dump, locktest, update.
 */

#include "FreeRTOS.h"
#include "task.h"

#include "regs.h"
#include "dso510.h"
#include "battery.h"
#include "buzzer.h"
#include "siggen.h"
#include "input.h"
#include "dso510_rtos.h"
#include "usb_serial.h"
#include "update.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static void banner(void)
{
  uart_puts("\n\n");
  uart_puts("========================================\n");
  uart_puts(" DSO-510 custom firmware (FreeRTOS)\n");
  uart_puts(" AT32F403AVGT7 @ 240 MHz\n");
  uart_puts("========================================\n");
  uart_puts(" clocks : HEXT 8 MHz -> PLL 240 MHz\n");
  uart_puts("          AHB 240, APB1/2 120 MHz\n");
  uart_puts(" kernel : FreeRTOS 11, 1 kHz tick, ");
  uart_printf("%u Hz\n", (unsigned)configTICK_RATE_HZ);
  uart_puts(" uart   : USART1 PA9 TX / PA10 RX, 115200 8N1\n");
  uart_puts(" flash  : W25Q64 on SPI3, CS PD12\n");
  uart_puts(" lcd    : XMC bank1, cmd 0x6001FFFE, data 0x60020000\n");
  uart_puts("========================================\n");
  uart_puts("type 'help' for commands\n");
}

static void print_help(void)
{
  uart_puts("commands:\r\n");
  uart_puts("  help        this text\r\n");
  uart_puts("  info        uptime, key, charger, battery, DMA, heap state\r\n");
  uart_puts("  tasks       FreeRTOS task table\r\n");
  uart_puts("  flash       read W25Q64 JEDEC/MID\r\n");
  uart_puts("  keys        raw state of each button (PWR, RUN, UP, ...)\r\n");
  uart_puts("  keys flush  drop queued button events\r\n");
  uart_puts("  key         debounced/fake key state (input service)\r\n");
  uart_puts("  key press|release|tap <n|name>  inject a fake edge (2..9)\r\n");
  uart_puts("  key chord   inject MODE+OK (then release both)\r\n");
  uart_puts("  pwrdbg      PWR/PD2 EXINT2 shutdown state (diagnostic)\r\n");
  uart_puts("  lcd         re-init LCD and redraw the status page\r\n");
  uart_puts("  siggen      print the signal generator state\r\n");
  uart_puts("  siggen on|off  start / stop the signal generator output\r\n");
  uart_puts("              (off after boot; a wave or 'on' starts it)\r\n");
  uart_puts("  siggen <wave> [hz] [mVpp] [duty]\r\n");
  uart_puts("              sine square full revstep saw half lorentz sink\r\n");
  uart_puts("  sine on     alias for 'siggen sine' + start\r\n");
  uart_puts("  sine off    alias for 'siggen off'\r\n");
  uart_puts("  buzzer off  silence the buzzer\r\n");
  uart_puts("  scope [n] [hz]  capture external ADC and print CSV\r\n");
  uart_puts("  scope live [on|off|hz]  status-page preview (15 Hz by default)\r\n");
  uart_puts("  usb on      dedicated USB streaming mode for the PC GUI\r\n");
  uart_puts("              (binary frames; any key or 'usb off' exits)\r\n");
  uart_puts("  usb off     leave USB streaming mode\r\n");
  uart_puts("  battery     battery voltage, capacity, charger state\r\n");
  uart_puts("  selftest    run peripheral checks\r\n");
  uart_puts("  test        interactive test screen: buttons, probe cal, loop "
            "test\r\n");
  uart_puts("  test exit   leave the test screen\r\n");
  uart_puts("  test reset  clear the button coverage and calibration results\r\n");
  uart_puts("  test cal    restart the probe calibration wizard\r\n");
  uart_puts("  test report print the test screen results\r\n");
  uart_puts("  test trig   DAC -> probe trigger test (also: hold DOWN)\r\n");
  uart_puts("  test ref [mVpp]  CAL signal amplitude, default 3000 mVpp\r\n");
  uart_puts("  test key <n>  inject a press (2..9; PWR powers the device off)\r\n");
  uart_puts("              the loop test (RUN) has a progress page; OK returns\r\n");
  uart_puts("  (physical MODE+OK toggles the status/test page)\r\n");
  uart_puts("  cal [clear]  probe calibration applied to captures\r\n");
  uart_puts("  frontend [n]  analog front-end range 0..9 (default from settings)\r\n");
  uart_puts("  coupling [ac|dc]  input coupling: AC (default) or DC\r\n");
  uart_puts("  shot        stream the framebuffer as raw RGB565 (tools/screenshot.py)\r\n");
  uart_puts("  off         power off (drives PD3 low)\r\n");
  uart_puts("  iap hold    reset and wait for OK-held (physical key)\r\n");
  uart_puts("  iapflag     show the bootloader upgrade flag\r\n");
  uart_puts("  dump [a] [n] hex dump internal flash (default 08000000 7000)\r\n");
  uart_puts("  dacdbg      dump TMR6/DAC/DMA2 registers (diagnostic)\r\n");
  uart_puts("  dacrate     measure the DAC DMA request rate (want ~100 kHz)\r\n");
  uart_puts("  locktest    verify PD13 GPIO write-protect lock\r\n");
  uart_puts("  update <len> <crc32>  stage and program a new app image\r\n");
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

/* ------------------------------------------------------------------ */
/* Scope command helpers                                              */
/* ------------------------------------------------------------------ */
/* One shared capture snapshot: scope_view_t is ~2 KiB and both callers run in
 * the console task (3 KiB stack), so it must not live on the stack. */
static scope_view_t s_view;

static void scope_live_report(void)
{
  uint32_t hz = app_scope_live_hz();
  if (hz == 0u) {
    uart_puts("scope live: off (the status page keeps the last capture)\r\n");
  } else {
    uart_printf("scope live: %lu Hz on the status page, %lu captures, "
                "last rc=%d\r\n",
                (unsigned long)hz,
                (unsigned long)app_scope_live_captures(),
                app_scope_live_last_rc());
  }
}

static void cmd_scope(const char *args)
{
  uint32_t count = 512u;
  uint32_t rate = 100000u;

  const char *p = args;
  while (*p == ' ') p++;

  /* `scope live [on|off|<hz>]`: continuous preview on the status page. */
  if (strncmp(p, "live", 4) == 0) {
    p += 4;
    while (*p == ' ') p++;
    if (*p == 0) {
      scope_live_report();
      return;
    }
    if (strncmp(p, "off", 3) == 0) {
      app_scope_live_set(0u);
    } else if (strncmp(p, "on", 2) == 0) {
      app_scope_live_set(APP_SCOPE_LIVE_DEFAULT_HZ);
    } else {
      char *end = (char *)p;
      uint32_t hz = (uint32_t)strtoul(p, &end, 0);
      app_scope_live_set(hz);
    }
    scope_live_report();
    return;
  }

  if (*p) {
    char *end = (char *)p;
    count = (uint32_t)strtoul(end, &end, 0);
    p = end;
    while (*p == ' ') p++;
    if (*p) {
      rate = (uint32_t)strtoul(p, &end, 0);
    }
  }

  int rc = app_scope_capture(count, rate, 5000u);
  if (rc == -2) {
    uart_puts("scope: capture task busy\r\n");
    return;
  }
  if (rc == -3) {
    uart_puts("scope: capture timeout\r\n");
    return;
  }
  if (rc != 0) {
    uart_puts("scope capture failed (timeout)\r\n");
    return;
  }

  app_scope_view(&s_view);
  uart_printf("# capture ok count=%lu rate=%luHz trigger=%lu unit=%s\r\n",
              (unsigned long)s_view.count, (unsigned long)s_view.rate,
              (unsigned long)s_view.trigger, s_view.mv ? "mV" : "counts");
  app_scope_print_csv(&s_view);
}

static void cmd_battery(void)
{
  battery_view_t b;
  battery_snapshot(&b);

  if (!b.valid) {
    uart_puts("battery: no sample yet (house task polls once per second)\r\n");
    return;
  }

  uart_printf("battery  : raw=%u adc=%lu mV pack=%lu mV\r\n", b.raw,
              (unsigned long)battery_adc_mv(b.raw), (unsigned long)b.mv);
  uart_printf("range    : raw %u..%u -> pack %lu..%lu mV (since boot)\r\n",
              b.raw_min, b.raw_max,
              (unsigned long)battery_mv(b.raw_min),
              (unsigned long)battery_mv(b.raw_max));
  uart_printf("capacity : %lu%% (sampled %lu ms ago)\r\n",
              (unsigned long)b.pct, (unsigned long)b.age_ms);
  uart_printf("rest     : %lu mV (%s)\r\n", (unsigned long)b.rest_mv,
              b.charging ? "charger attached, capacity from rest estimate"
                         : "pack at rest, capacity from pack");
  uart_printf("charger  : %s\r\n", battery_charging() ? "yes" : "no");
  uart_printf("scale    : %lu mV full scale (BATTERY_FULLSCALE_MV), "
              "charger offset %lu mV (BATTERY_CHARGER_OFFSET_MV)\r\n",
              (unsigned long)BATTERY_FULLSCALE_MV,
              (unsigned long)BATTERY_CHARGER_OFFSET_MV);
}

/* Stream the 320x240 RGB565 framebuffer so a host can save it as a PNG.  The
 * binary payload goes over USB CDC only: USART1 at 115200 would take 13 s for
 * 150 KiB and would stall the console for that long. */
static void cmd_shot(void)
{
  if (!usb_serial_connected()) {
    uart_puts("shot: no USB host attached (payload is 153600 bytes)\r\n");
    return;
  }

  uart_printf("shot: framebuffer %ux%u rgb565le %lu bytes\r\n",
              (unsigned)GUI_WIDTH, (unsigned)GUI_HEIGHT,
              (unsigned long)((uint32_t)GUI_WIDTH * GUI_HEIGHT * 2u));

  /* The gui task draws under the ui lock, so holding it freezes the buffer.
   * The house task waits for it; that is a few hundred ms for a diagnostic. */
  (void)app_ui_lock();
  const uint16_t *fb = gui_framebuffer();
  uint32_t count = (uint32_t)GUI_WIDTH * GUI_HEIGHT;
  for (uint32_t i = 0; i < count; i++) {
    uint16_t px = fb[i];
    usb_serial_putc((char)(px & 0xFFu));
    usb_serial_putc((char)(px >> 8));
  }
  app_ui_unlock();

  uart_puts("shot: end\n");
}

/* Probe calibration as seen by the capture pipeline (board-level state). */
static void cmd_cal(const char *args)
{
  const char *p = args;
  while (*p == ' ') p++;

  if (strncmp(p, "clear", 5) == 0) {
    dso510_cal_clear();
    /* Refresh the published view so it stops claiming mV. */
    (void)app_scope_capture(512u, 100000u, 2000u);
    uart_puts("cal: cleared (captures are raw counts again)\r\n");
    app_ui_refresh();
    return;
  }

  dso510_cal_t c;
  dso510_cal_get(&c);
  if (!c.valid) {
    uart_puts("cal: none (captures are raw ADC counts)\r\n");
    return;
  }
  uart_printf("cal      : range %d, %lu mVpp over %ld counts, bias %ld\r\n",
              c.range, (unsigned long)c.ref_mvpp, (long)c.pp_counts,
              (long)c.bias);
  uart_printf("gain     : %ld.%ld mV/count, %ld mV full scale\r\n",
              (long)(c.uv_per_count / 1000),
              (long)(((c.uv_per_count < 0 ? -c.uv_per_count : c.uv_per_count) %
                      1000) / 100),
              (long)c.full_scale_mv);
  uart_printf("measured : %lu ms ago (seq %lu)\r\n",
              (unsigned long)(millis() - c.when_ms), (unsigned long)c.seq);
}

static void cmd_test(const char *args)
{
  const char *p = args;
  while (*p == ' ') p++;

  if (*p == '\0') {
    if (app_test_active()) {
      app_test_report();
    } else {
      app_test_enter();
      app_test_report();
    }
    return;
  }

  if (strcmp(p, "exit") == 0) {
    if (app_test_active()) {
      app_test_exit();
    } else {
      uart_puts("test: the test screen is not active\r\n");
    }
  } else if (strcmp(p, "trig") == 0) {
    if (!app_test_active()) {
      app_test_enter();
    }
    uart_puts("test: trigger test (DAC square -> probe -> trigger)\r\n");
    app_test_trigger_run();
  } else if (strcmp(p, "reset") == 0) {
    app_test_reset();
  } else if (strcmp(p, "cal") == 0) {
    if (!app_test_active()) {
      app_test_enter();
    }
    app_test_start_cal();
  } else if (strcmp(p, "report") == 0) {
    app_test_report();
  } else if (strncmp(p, "key", 3) == 0) {
    /* Inject a press through the same path as the house task, so the wizard
     * can be exercised without hands on the buttons (and from a script). */
    const char *q = p + 3;
    while (*q == ' ') q++;
    if (*q == '\0') {
      uart_puts("test: usage: test key <2..9> (PWR is not testable)\r\n");
    } else if (!app_test_active()) {
      uart_puts("test: the test screen is not active (run `test` first)\r\n");
    } else {
      int code = (int)strtoul(q, NULL, 0);
      uart_printf("test: injected key %s (acts as a completed hold)\r\n",
                  key_name(code));
      (void)app_test_key_inject(code);
    }
  } else if (strncmp(p, "ref", 3) == 0) {
    const char *q = p + 3;
    while (*q == ' ') q++;
    if (*q == '\0') {
      uart_printf("test: reference %lu mV\r\n",
                  (unsigned long)app_test_ref_mv());
    } else {
      app_test_set_ref((uint32_t)strtoul(q, NULL, 0));
      uart_printf("test: reference %lu mV, re-measure the span step\r\n",
                  (unsigned long)app_test_ref_mv());
    }
  } else {
    uart_puts("test: usage: test [exit|reset|cal|report|ref [mV]|key <n>]\r\n");
  }
}

/* Fake input (`key ...`): scripted key edges without hands on the buttons.
 * Names are case-insensitive and a numeric code (KEY_PWR..KEY_LEFT) works too;
 * PWR is refused because PD2 is EXINT2 and power-off stays a hardware path. */
static int parse_key(const char *text)
{
  char name[8];
  unsigned n = 0;

  while (*text == ' ') {
    text++;
  }
  if (*text == '\0') {
    return 0;
  }

  if (*text >= '0' && *text <= '9') {
    char *end;
    unsigned long code = strtoul(text, &end, 0);
    while (*end == ' ') {
      end++;
    }
    if (*end == '\0' && code >= KEY_PWR && code <= KEY_LEFT) {
      return (int)code;
    }
    return 0;
  }

  while (*text != '\0' && *text != ' ' && n + 1u < sizeof(name)) {
    char c = *text++;
    if (c >= 'a' && c <= 'z') {
      c = (char)(c - 'a' + 'A');
    }
    name[n++] = c;
  }
  name[n] = '\0';
  while (*text == ' ') {
    text++;
  }
  if (*text != '\0') {
    return 0;
  }

  for (int code = KEY_PWR; code <= KEY_LEFT; code++) {
    if (strcmp(name, key_name(code)) == 0) {
      return code;
    }
  }
  return 0;
}

static void print_key_state(void)
{
  uart_puts("key state:");
  for (int i = KEY_PWR; i <= KEY_LEFT; i++) {
    uart_printf(" %s=%d", key_name(i), input_key_down(i));
    if (input_key_down(i)) {
      uart_printf("(%lums)", (unsigned long)input_held_ms(i));
    }
  }
  uart_puts("\r\nkey raw  :");
  for (int i = KEY_PWR; i <= KEY_LEFT; i++) {
    uart_printf(" %s=%d", key_name(i), key_is_down(i));
  }
  uart_puts("\r\n");
}

static void cmd_key(const char *args)
{
  const char *p = args;
  while (*p == ' ') {
    p++;
  }

  if (*p == '\0') {
    print_key_state();
    return;
  }

  const char *key_text = NULL;
  int action = 0; /* 1 press, 2 release, 3 tap, 4 chord */

  if (strncmp(p, "press", 5) == 0 && (p[5] == ' ' || p[5] == '\0')) {
    action = 1;
    key_text = p + 5;
  } else if (strncmp(p, "release", 7) == 0 &&
             (p[7] == ' ' || p[7] == '\0')) {
    action = 2;
    key_text = p + 7;
  } else if (strncmp(p, "tap", 3) == 0 && (p[3] == ' ' || p[3] == '\0')) {
    action = 3;
    key_text = p + 3;
  } else if (strcmp(p, "chord") == 0) {
    action = 4;
  }

  if (action == 0) {
    uart_puts("key: usage: key [press|release|tap <n|name> | chord]\r\n");
    return;
  }

  if (action == 4) {
    if (input_inject_chord() == 0) {
      uart_puts("key: injected chord MODE+OK (release both when done)\r\n");
    } else {
      uart_puts("key: chord failed (MODE/OK already down or queue full)\r\n");
    }
    return;
  }

  int key = parse_key(key_text);
  if (key == 0) {
    uart_puts("key: unknown key (use a name like RUN or a code 2..9)\r\n");
    return;
  }
  if (key == KEY_PWR) {
    uart_puts("key: PWR is EXINT2 and cannot be injected\r\n");
    return;
  }

  if (action == 1) {
    if (input_inject_press(key) == 0) {
      uart_printf("key: injected press %s\r\n", key_name(key));
    } else {
      uart_printf("key: %s is already down (or the queue is full)\r\n",
                  key_name(key));
    }
  } else if (action == 2) {
    if (input_inject_release(key) == 0) {
      uart_printf("key: injected release %s\r\n", key_name(key));
    } else {
      uart_printf("key: %s is not down (or the queue is full)\r\n",
                  key_name(key));
    }
  } else if (input_inject_press(key) != 0) {
    uart_printf("key: %s is already down (or the queue is full)\r\n",
                key_name(key));
  } else if (input_inject_release(key) == 0) {
    uart_printf("key: injected tap %s\r\n", key_name(key));
  } else {
    uart_printf("key: tap %s failed, the key stayed down\r\n", key_name(key));
  }
}

/* Signal generator (board-level DAC1/TMR6/DMA2 C3 path, siggen.c). */
static void print_siggen(void)
{
  siggen_state_t st;
  siggen_snapshot(&st);

  uart_printf("siggen: %s %lu Hz, %lu mVpp, duty %lu%%\r\n",
              siggen_wave_name(st.wave), (unsigned long)st.hz,
              (unsigned long)st.mv, (unsigned long)st.duty);
  uart_printf("        %s, tmr6 div=%lu pr=%lu, output %s\r\n",
              st.running ? "running" : "stopped", (unsigned long)st.div,
              (unsigned long)st.pr,
              st.dma == SIGGEN_DMA_RUNNING
                  ? "dma"
                  : (st.dma == SIGGEN_DMA_SOFTWARE
                         ? "software"
                         : (st.dma == SIGGEN_DMA_OFF ? "off" : "?")));
}

/* siggen [on|off|<wave> [hz] [mVpp] [duty]] */
static void cmd_siggen(const char *args)
{
  while (*args == ' ') {
    args++;
  }
  if (*args == '\0') {
    print_siggen();
    return;
  }
  if (strcmp(args, "on") == 0) {
    siggen_start();
    print_siggen();
    return;
  }
  if (strcmp(args, "off") == 0) {
    siggen_stop();
    uart_puts("siggen off\r\n");
    return;
  }

  char name[16];
  size_t n = 0;
  while (*args != '\0' && *args != ' ' && n < sizeof(name) - 1u) {
    name[n++] = *args++;
  }
  name[n] = '\0';

  siggen_wave_t wave;
  if (!siggen_wave_from_name(name, &wave)) {
    uart_printf("unknown wave '%s': sine square full revstep saw half "
                "lorentz sink\r\n",
                name);
    return;
  }

  siggen_set_wave(wave);

  char *p = (char *)args;
  while (*p == ' ') {
    p++;
  }
  if (*p != '\0') {
    siggen_set_frequency((uint32_t)strtoul(p, &p, 0));
    while (*p == ' ') {
      p++;
    }
    if (*p != '\0') {
      siggen_set_amplitude((uint32_t)strtoul(p, &p, 0));
      while (*p == ' ') {
        p++;
      }
      if (*p != '\0') {
        siggen_set_duty((uint32_t)strtoul(p, &p, 0));
      }
    }
  }

  siggen_start();
  print_siggen();
}

/* Analog front-end range switch (stock FUN_08008834).  The pins are inputs
 * driven through their pull direction, so read the pull back from ODT. */
static void cmd_frontend(const char *args)
{
  const char *p = args;
  while (*p == ' ') p++;
  if (*p != '\0') {
    frontend_set_range((int)strtol(p, NULL, 0));
  }

  uart_printf("frontend: range %d (saved %d)\r\n", frontend_range(),
              frontend_saved_range());
  uart_printf("  PC4=%d PC5=%d PE6=%d PE5=%d PE4=%d (high=1)\r\n",
              (int)((GPIOC->odt >> 4) & 1u), (int)((GPIOC->odt >> 5) & 1u),
              (int)((GPIOE->odt >> 6) & 1u), (int)((GPIOE->odt >> 5) & 1u),
              (int)((GPIOE->odt >> 4) & 1u));
  uart_printf("  CFG  GPIOC=%08lX GPIOE=%08lX\r\n",
              (unsigned long)GPIOC->cfglr, (unsigned long)GPIOE->cfglr);
}

/* Input coupling (PC5).  AC is the factory setting and the one the probe
 * calibration and the test page assume; DC is the stock app's other setting. */
static void cmd_coupling(const char *args)
{
  const char *p = args;
  while (*p == ' ') p++;
  if (*p != '\0') {
    if (strcmp(p, "ac") == 0 || strcmp(p, "AC") == 0) {
      dso510_scope_set_coupling(DSO510_COUPLING_AC);
    } else if (strcmp(p, "dc") == 0 || strcmp(p, "DC") == 0) {
      dso510_scope_set_coupling(DSO510_COUPLING_DC);
    } else {
      uart_puts("usage: coupling [ac|dc]\r\n");
      return;
    }
  }
  uart_printf("coupling: %s (PC5=%d)\r\n",
              dso510_scope_coupling_name(dso510_scope_coupling()),
              (int)((GPIOC->odt >> 5) & 1u));
}

static void handle_command(const char *cmd)
{
  if (strcmp(cmd, "help") == 0) {
    print_help();
  } else if (strcmp(cmd, "info") == 0) {
    ui_state_t *ui = app_ui_lock();
    uint32_t uptime = millis();
    int last_key = ui->last_key;
    int dma_ok = ui->dma_ok;
    uint32_t frames = ui->frames;
    app_ui_unlock();

    uart_printf("uptime   : %lu ms\r\n", (unsigned long)uptime);
    uart_printf("tick     : %lu\r\n", (unsigned long)xTaskGetTickCount());
    uart_printf("last key : %s\r\n", key_name(last_key));
    uart_printf("charger  : %d\r\n", battery_charging());
    {
      battery_view_t b;
      battery_snapshot(&b);
      if (b.valid) {
        uart_printf("battery  : %lu mV (%lu%%), raw %u, adc %lu mV\r\n",
                    (unsigned long)battery_voltage_mv(),
                    (unsigned long)battery_percent_estimate(), b.raw,
                    (unsigned long)battery_adc_mv(b.raw));
      } else {
        uart_puts("battery  : no sample yet\r\n");
      }
    }
    uart_printf("dma      : %s\r\n",
                dma_ok > 0 ? "running"
                           : (dma_ok == SIGGEN_DMA_SOFTWARE
                                  ? "software"
                                  : (dma_ok == SIGGEN_DMA_OFF ? "off" : "?")));
    uart_printf("heap     : %lu free, %lu min ever\r\n",
                (unsigned long)xPortGetFreeHeapSize(),
                (unsigned long)xPortGetMinimumEverFreeHeapSize());
    /* One live preview update is one page draw + framebuffer flush. */
    uart_printf("redraw   : %lu frames, %lu ms avg, %lu ms max\r\n",
                (unsigned long)frames,
                (unsigned long)app_gui_redraw_avg_ms(),
                (unsigned long)app_gui_redraw_max_ms());
  } else if (strcmp(cmd, "tasks") == 0) {
    app_debug_report();
  } else if (strcmp(cmd, "flash") == 0) {
    uint32_t id = flash_read_jedec_id();
    uint32_t mid = flash_read_mid();
    ui_state_t *ui = app_ui_lock();
    ui->flash_id = id;
    ui->flash_mid = mid;
    app_ui_unlock();
    uart_printf("JEDEC ID : 0x%06lX\r\n", (unsigned long)id);
    uart_printf("MID/Dev  : 0x%04lX\r\n", (unsigned long)mid);
    app_ui_refresh();
  } else if (strcmp(cmd, "keys") == 0 || strncmp(cmd, "keys ", 5) == 0) {
    /* Raw state stays readable straight from the pins, independent of the
     * event queue; `keys flush` empties the queue between tests. */
    const char *arg = cmd + 4;
    while (*arg == ' ') {
      arg++;
    }
    if (strcmp(arg, "flush") == 0) {
      input_flush();
      uart_puts("keys: event queue flushed\r\n");
    } else if (*arg != '\0') {
      uart_puts("keys: usage: keys [flush]\r\n");
    }
    uart_puts("keys:");
    for (int i = 1; i <= 9; i++) {
      uart_printf(" %s=%d", key_name(i), key_is_down(i));
    }
    uart_puts("\r\n");
  } else if (strcmp(cmd, "pwrdbg") == 0) {
    power_key_debug();
  } else if (strcmp(cmd, "key") == 0 || strncmp(cmd, "key ", 4) == 0) {
    cmd_key(cmd + 3);
  } else if (strcmp(cmd, "lcd") == 0) {
    app_ui_reinit_lcd();
    uart_puts("LCD re-initialised by the GUI task\r\n");
  } else if (strcmp(cmd, "sine on") == 0) {
    siggen_set_wave(SIGGEN_SINE);
    siggen_start();
    uart_puts("DAC sine on\r\n");
  } else if (strcmp(cmd, "sine off") == 0) {
    siggen_stop();
    uart_puts("DAC sine off\r\n");
  } else if (strcmp(cmd, "siggen") == 0 || strncmp(cmd, "siggen ", 7) == 0) {
    cmd_siggen(cmd + 6);
  } else if (strcmp(cmd, "buzzer off") == 0) {
    buzzer_off();
    uart_puts("buzzer off\r\n");
  } else if (strcmp(cmd, "battery") == 0) {
    cmd_battery();
  } else if (strcmp(cmd, "test") == 0 || strncmp(cmd, "test ", 5) == 0) {
    cmd_test(cmd + 4);
  } else if (strcmp(cmd, "cal") == 0 || strncmp(cmd, "cal ", 4) == 0) {
    cmd_cal(cmd + 3);
  } else if (strcmp(cmd, "shot") == 0) {
    cmd_shot();
  } else if (strcmp(cmd, "frontend") == 0 || strncmp(cmd, "frontend ", 9) == 0) {
    cmd_frontend(cmd + 8);
  } else if (strcmp(cmd, "coupling") == 0 ||
             strncmp(cmd, "coupling ", 9) == 0) {
    cmd_coupling(cmd + 8);
  } else if (strncmp(cmd, "scope", 5) == 0) {
    cmd_scope(cmd + 5);
  } else if (strcmp(cmd, "usb on") == 0 || strcmp(cmd, "usb") == 0) {
    if (app_usb_active()) {
      app_usb_report();
    } else {
      app_usb_enter();
    }
  } else if (strcmp(cmd, "usb off") == 0) {
    if (app_usb_active()) {
      app_usb_exit("console");
    } else {
      uart_puts("usb: not in streaming mode\r\n");
    }
  } else if (strcmp(cmd, "usb status") == 0) {
    if (app_usb_active()) {
      app_usb_report();
    } else {
      uart_puts("usb: streaming mode is off\r\n");
    }
  } else if (strcmp(cmd, "selftest") == 0) {
    uart_puts("selftest:\r\n");
    uart_printf("  clock       : %s (uptime %lu ms)\r\n",
                millis() != 0 ? "PASS" : "FAIL", (unsigned long)millis());
    uint32_t jedec = flash_read_jedec_id();
    uart_printf("  spi flash   : %s (0x%06lX)\r\n",
                (jedec != 0 && jedec != 0xFFFFFF) ? "PASS" : "FAIL",
                (unsigned long)jedec);
    uart_printf("  charger     : %d\r\n", battery_charging());
    {
      battery_view_t b;
      battery_snapshot(&b);
      if (b.valid) {
        uart_printf("  battery     : %lu mV (%lu%%), raw %u\r\n",
                    (unsigned long)b.mv, (unsigned long)b.pct, b.raw);
      } else {
        uart_puts("  battery     : no sample yet\r\n");
      }
    }
    uart_printf("  batt table  : %s\r\n",
                battery_selftest() == 0 ? "PASS" : "FAIL");
    uart_printf("  keys        :");
    for (int i = 1; i <= 9; i++) {
      uart_printf(" %s=%d", key_name(i), key_is_down(i));
    }
    uart_puts("\r\n");

    int rc = app_scope_capture(256u, 100000u, 5000u);
    if (rc == 0) {
      app_scope_view(&s_view);
      uart_printf("  scope       : PASS (min=%d max=%d %s, rate=%luHz)\r\n",
                  s_view.min, s_view.max, s_view.mv ? "mV" : "counts",
                  (unsigned long)s_view.rate);
    } else {
      uart_printf("  scope       : FAIL (rc=%d)\r\n", rc);
    }

    ui_state_t *ui = app_ui_lock();
    int dma_ok = ui->dma_ok;
    app_ui_unlock();
    if (dma_ok == SIGGEN_DMA_RUNNING || dma_ok == SIGGEN_DMA_SOFTWARE) {
      uart_printf("  dac dma     : %s\r\n",
                  dma_ok > 0 ? "running" : "software fallback");
    } else {
      /* The generator is off by default: probe the path and put it back. */
      uart_printf("  dac dma     : %s (probed)\r\n",
                  siggen_selftest() ? "PASS" : "FAIL, no DMA requests");
    }
    uart_printf("  heap        : %lu free\r\n",
                (unsigned long)xPortGetFreeHeapSize());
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
  } else if (strcmp(cmd, "dacdbg") == 0) {
    siggen_debug_dump();
  } else if (strcmp(cmd, "dacrate") == 0) {
    siggen_rate_test();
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

/* ------------------------------------------------------------------ */
/* Key gesture policy (console task only)                             */
/* ------------------------------------------------------------------ */
/* The input service (src/input/) only reports edges: PRESS / RELEASE / CHORD,
 * each with the timestamp of the press it belongs to.  What a hold means is
 * decided here, on the console's 1 ms tick, so it still fires while the key is
 * down instead of only on the release.  A gesture is remembered by the press
 * timestamp that triggered it, which makes it fire exactly once per press and
 * re-arm on the next one.  Extend this loop for anything time-based (a
 * hold-to-repeat scroll would live here too: see input_held_ms()). */
static uint32_t s_hold_ms[KEY_LEFT + 1];
static uint32_t s_long_ms[KEY_LEFT + 1];

/* The test page needs long holds (and exercises the buttons), so the 3 s reset
 * escape is parked there.  `iap hold` still works. */
static void console_long_press(int key)
{
  if (app_test_active()) {
    return;
  }

  uart_printf("\r\nLong press on %s -> reset\r\n", key_name(key));
  delay_ms(50);
  system_reset();
}

static void console_key_gestures(void)
{
  /* MODE+OK is a gesture of its own: holding the chord must never start a test
   * or reset the device, so neither threshold is evaluated while it is down. */
  if (input_chord_down()) {
    return;
  }

  for (int key = KEY_RUN; key <= KEY_LEFT; key++) { /* PWR is an EXINT */
    uint32_t down = input_press_ms(key);
    if (down == 0u) {
      s_hold_ms[key] = 0u;
      s_long_ms[key] = 0u;
      continue;
    }

    uint32_t held = millis() - down;
    if (held >= KEY_HOLD_MS && s_hold_ms[key] != down) {
      s_hold_ms[key] = down;
      (void)app_test_hold(key); /* prints its own console line when it acts */
    }
    if (held >= KEY_LONG_MS && s_long_ms[key] != down) {
      s_long_ms[key] = down;
      console_long_press(key);
    }
  }
}

/* Catch a gesture that the tick loop above could not see.
 *
 * The console is single-threaded: while it is inside a capture, a test run or
 * the updater, nobody evaluates the thresholds, so a press that started and
 * ended in that window would lose its hold/long-press.  The release event
 * carries the press length, so it is caught here instead - same thresholds,
 * same once-per-press rule (keyed by the press timestamp). */
static void console_gesture_on_release(int key, uint32_t down_ms,
                                      uint32_t held_ms)
{
  if (held_ms >= KEY_HOLD_MS && s_hold_ms[key] != down_ms) {
    s_hold_ms[key] = down_ms;
    (void)app_test_hold(key);
  }
  if (held_ms >= KEY_LONG_MS && s_long_ms[key] != down_ms) {
    s_long_ms[key] = down_ms;
    console_long_press(key);
  }
}

/* ------------------------------------------------------------------ */
/* Console task                                                       */
/* ------------------------------------------------------------------ */
void app_console_task(void *arg)
{
  (void)arg;
  char line[80];
  unsigned line_len = 0;

  for (;;) {
    usb_serial_poll();

    /* Firmware update: the receive loop must stay tight so the CDC ring never
     * overruns.  This is the same busy phase the bare-metal build had; the
     * GUI and key tasks simply do not run until the new image is booted. */
    if (dso510_update_active()) {
      dso510_update_poll();
      continue;
    }

    /* Dedicated USB streaming mode: any button press leaves it.  The event is
     * consumed here so the normal console/test gestures do not also run. */
    if (app_usb_active()) {
      input_event_t ev;
      int exit_key = 0;
      while (input_receive(&ev)) {
        if (ev.kind == INPUT_EVENT_PRESS || ev.kind == INPUT_EVENT_CHORD) {
          ui_state_t *ui = app_ui_lock();
          ui->last_key = ev.key;
          app_ui_unlock();
          exit_key = ev.key;
          break;
        }
      }
      if (exit_key != 0) {
        /* The press that leaves USB mode must not fall through to the normal
         * hold/long-press policy: a key held after the exit would otherwise
         * start a test or reset the scope. */
        s_hold_ms[exit_key] = s_long_ms[exit_key] =
            input_press_ms(exit_key);
        app_usb_exit_key(exit_key);
        app_ui_refresh();
        continue;
      } else {
        app_usb_poll();
        vTaskDelay(1);
        continue;
      }
    }

    input_event_t ev;
    while (input_receive(&ev)) {
      switch (ev.kind) {
      case INPUT_EVENT_PRESS: {
        /* `last_key` is display state: the GUI header shows it, and the input
         * service itself never touches the ui snapshot. */
        ui_state_t *ui = app_ui_lock();
        ui->last_key = ev.key;
        app_ui_unlock();
        app_ui_refresh();

        int used = app_test_key(ev.key);
        uart_printf("\r\nKEY %s down (t=%lu ms)%s\r\n> ", key_name(ev.key),
                    (unsigned long)ev.down_ms, used ? " [test]" : "");
        break;
      }
      case INPUT_EVENT_RELEASE:
        uart_printf("\r\nKEY %s up (held %lu ms)\r\n> ", key_name(ev.key),
                    (unsigned long)ev.held_ms);
        /* A hold/long press whose window fell inside a blocked console. */
        console_gesture_on_release(ev.key, ev.down_ms, ev.held_ms);
        break;
      case INPUT_EVENT_CHORD:
        /* MODE+OK: flip between the status and test pages.  The chord owns the
         * holds of both keys: mark their presses as handled so releasing the
         * pair later cannot fall through to "run the probe calibration". */
        s_hold_ms[KEY_MODE] = s_long_ms[KEY_MODE] = input_press_ms(KEY_MODE);
        s_hold_ms[KEY_OK] = s_long_ms[KEY_OK] = input_press_ms(KEY_OK);
        uart_printf("\r\nCHORD %s+%s\r\n", key_name(KEY_MODE),
                    key_name(KEY_OK));
        if (app_test_active()) {
          app_test_exit();
        } else {
          app_test_enter();
        }
        uart_puts("> ");
        break;
      default:
        break;
      }
    }

    /* Hold / long-press policy on top of the raw edges. */
    console_key_gestures();

    int ch = uart_getc();
    if (ch >= 0) {
      if (ch == '\r' || ch == '\n') {
        if (line_len) {
          line[line_len] = '\0';
          uart_puts("\r\n");
          handle_command(line);
          line_len = 0;
          if (!dso510_update_active() && !app_usb_active()) {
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

    /* 1 kHz tick: poll USB once per tick, which keeps the CDC console
     * responsive while leaving the CPU to the other tasks. */
    vTaskDelay(1);
  }
}

/* ------------------------------------------------------------------ */
/* Bring-up                                                           */
/* ------------------------------------------------------------------ */
static void create_task(TaskFunction_t fn, const char *name, uint32_t stack,
                        UBaseType_t prio)
{
  TaskHandle_t handle = NULL;
  if (xTaskCreate(fn, name, stack, NULL, prio, &handle) != pdPASS) {
    uart_printf("rtos: failed to create task '%s'\r\n", name);
    for (;;) {
      __asm volatile("nop");
    }
  }
}

int main(void)
{
  clock_init();
  systick_init();
  usb_serial_init();
  uart1_init(115200);

  banner();

  spi3_init();
  w25q_reset();
  uint32_t flash_id = flash_read_jedec_id();
  uint32_t flash_mid = flash_read_mid();
  uart_printf("JEDEC ID : 0x%06lX\r\n", (unsigned long)flash_id);
  uart_printf("MID/Dev  : 0x%04lX\r\n", (unsigned long)flash_mid);

  keys_init();
  power_key_init(); /* PD2 -> EXINT2; armed by the input task */

  backlight_init();
  buzzer_init();
  uart_puts("LCD init...\r\n");
  (void)lcd_init();
  gui_init();
  uart_puts("LCD init done\r\n");

  if (siggen_init() != 0) {
    uart_puts("siggen: failed to create the generator mutex\r\n");
  }
  uart_puts("siggen: ready (PA4 off; 'siggen sine' or 'sine on' starts it)\r\n");
  frontend_init();
  uart_printf("analog front end ready (range %d, stock saved %d)\r\n",
              frontend_range(), frontend_saved_range());
  dso510_scope_init();
  uart_printf("scope front end ready (PB0-7 data, PB8 clock, coupling %s)\r\n",
              dso510_scope_coupling_name(dso510_scope_coupling()));

  int batt_rc = battery_init();
  {
    uint16_t raw = 0;
    if (batt_rc != 0) {
      uart_printf("battery: ADC init failed (rc=%d)\r\n", batt_rc);
    } else if (battery_read(&raw) == 0) {
      uint32_t mv = battery_mv(raw);
      int charging = battery_charging();
      uart_printf("battery: %lu mV (%lu%%), raw %u, adc %lu mV, charger %s\r\n",
                  (unsigned long)mv,
                  (unsigned long)(charging ? battery_percent_charging(mv)
                                           : battery_percent(mv)),
                  raw, (unsigned long)battery_adc_mv(raw),
                  charging ? "yes" : "no");
    } else {
      uart_puts("battery: ADC conversion timed out\r\n");
    }
  }

  /* Calibration state (mutex + defaults) must exist before any task runs. */
  if (dso510_cal_init() != 0) {
    uart_puts("cal: failed to create the calibration mutex\r\n");
  }

  /* Shared state / queues must exist before the tasks start. */
  app_ui_init();
  if (input_init() != 0) {
    uart_puts("input: failed to create the event queue\r\n");
  }
  ui_state_t *ui = app_ui_lock();
  ui->flash_id = flash_id;
  ui->flash_mid = flash_mid;
  ui->dma_ok = SIGGEN_DMA_OFF; /* generator is off until asked for */
  app_ui_unlock();

  create_task(app_gui_task, "gui", APP_STACK_GUI, APP_PRIO_GUI);
  create_task(input_task, INPUT_TASK_NAME, INPUT_TASK_STACK,
              INPUT_TASK_PRIO);
  create_task(app_house_task, "house", APP_STACK_HOUSE, APP_PRIO_HOUSE);
  create_task(app_siggen_task, "siggen", APP_STACK_SIGGEN, APP_PRIO_SIGGEN);
  create_task(app_scope_task, "scope", APP_STACK_SCOPE, APP_PRIO_SCOPE);
  create_task(app_console_task, "console", APP_STACK_CONSOLE,
              APP_PRIO_CONSOLE);

  uart_printf("FreeRTOS %s: %u application tasks, %lu bytes heap free\r\n",
              tskKERNEL_VERSION_NUMBER, (unsigned)uxTaskGetNumberOfTasks(),
              (unsigned long)xPortGetFreeHeapSize());

  /* First redraw happens as soon as the GUI task starts. */
  app_ui_refresh();

  uart_puts("> ");

  vTaskStartScheduler();

  /* Only reached if the heap ran out while creating the idle task. */
  uart_puts("rtos: scheduler did not start\r\n");
  for (;;) {
    __asm volatile("nop");
  }
}
