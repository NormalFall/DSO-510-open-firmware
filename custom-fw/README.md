# DSO-510 custom firmware

A small **FreeRTOS-based** firmware for the FNIRSI DSO-510 (AT32F403AVGT7).
It is linked at the application base `0x08007000` and is meant to be loaded by
the vendor IAP bootloader, exactly like the official `APP_DSO-510_V2.0.5`
image.

**Hardware status:** verified on a DSO-510.  Cold boot initialises the XMC pin
mux and the LCD correctly, K1 powers the unit off via PD3, and the FreeRTOS
build runs with all six application tasks healthy (`tasks`:
console/gui/input/house/siggen/scope/IDLE).
In-app updates were verified from the RTOS build to the bare-metal image and
back, so both hand-over directions work.

> **RTOS build:** the firmware now runs on FreeRTOS (Cortex-M4F port,
> `heap_4`, native FreeRTOS API only).  The previous bare-metal build is
> preserved in git history.

The firmware is a **peripheral explorer / test image**, not a replacement
oscilloscope application.  It exercises the hardware map recovered in
[`../docs/notes/peripheral-layout.md`](../docs/notes/peripheral-layout.md):

| Function | Implementation |
| --- | --- |
| Clock tree | HEXT 8 MHz -> PLL 240 MHz, AHB 240, APB1/APB2 120 |
| Debug console | USB CDC-ACM (`/dev/ttyACM0`, 115200 8N1) and USART1 PA9/PA10 |
| SPI flash | W25Q64 on SPI3 (PC10/11/12, CS PD12), reads JEDEC + MID |
| LCD | ST7789-class 320x240 panel through XMC bank1; text UI + waveform preview |
| Backlight / PWM | best-effort copy of `FUN_08019F38` (TMR9 CH1/CH2, TMR14 CH1) |
| Keys | 9 keys: front panel `PWR`/`RUN`/`UP`/`DOWN`/`MODE`/`AUTO` plus the top wheel `LEFT`/`RIGHT`/`OK`, on PB13/14/15, PC6/7/8/9, PD2/PD13 |
| Signal generator | DAC1 on PA4, TMR6 + DMA2 channel 3; eight stock waveforms, **off after boot** until a console command or the test page enables it |
| Power | charger/USB detect on PA8; K1 (PD2) powers the unit off by driving PD3 low |
| Scope | external ADC bus PB0–PB7, PB8 = TMR4_CH3 clock, DMA1 C7, software trigger |
| Buzzer | TMR11 CH1 (PB9), silent by default; `buzzer_init()` / `buzzer_beep()` |

## RTOS architecture

The FreeRTOS kernel (`11.1.0`, Cortex-M4F port, `heap_4`) is vendored in
`third_party/freertos/`; the configuration lives in `include/FreeRTOSConfig.h`.
Board bring-up (clock tree, USB, UART, W25Q64, LCD, DAC, scope front end) still
runs top-to-bottom from `main()` before the scheduler starts, so a failure
there still prints on both consoles.

| Task | Prio | Stack | Responsibility |
| --- | --- | --- | --- |
| `console` | 4 | 3 KiB | USB CDC + USART1 command line, **only** writer to the consoles, in-app updater loop |
| `scope` | 3 | 2 KiB | owns TMR4 + DMA1 C7, captures on request, publishes the trace |
| `input` | 2 | 1 KiB | 10 ms key scan + debounce; posts PRESS/RELEASE/CHORD events with their press timestamp (PWR is EXINT2) |
| `house` | 2 | 1.25 KiB | 1 s battery sample (owns ADC1) |
| `siggen` | 2 | 1 KiB | supervises DAC1/TMR6/DMA2 C3 when it is running, software fallback if the DMA dies |
| `gui`  | 1 | 2 KiB | 320x240 framebuffer redraw (notification or 1 s timeout) |
| `IDLE` | 0 | 0.75 KiB | `wfi` |

Priorities and stack sizes are compile-time constants in
`src/page/dso510_rtos.h`, alongside `configTOTAL_HEAP_SIZE` (the `input` task
keeps its own pair in `src/input/input.h`).  Their *actual*
consumption is not written down anywhere: `tasks` prints each task's remaining
stack and `info` prints the free/minimum heap, so measure before resizing.

Queues, notifications and one mutex (`ui_state_t`) connect the tasks:

- the input task posts `INPUT_EVENT_PRESS` / `..._RELEASE` / `..._CHORD`
  items to a queue drained by `console`; each event carries the timestamp of
  the press it belongs to, so the console derives holds (`KEY_HOLD_MS`,
  `KEY_LONG_MS`) from `input_press_ms()` instead of from special events;
- `scope` receives `scope_request_t` items (buffer size + rate + requesting
  task) and replies with a task notification;
- `gui` waits on a task notification (`refresh` / `reinit`) with a 1 s timeout
  and draws from the mutex-protected `ui_state_t` snapshot.

Timing: SysTick runs at 1 kHz.  `SysTick_Handler()` in `src/rtos_time.c`
forwards to `xPortSysTickHandler()`, so `millis()` and `delay_ms()` keep the
same API as before — `delay_ms()` becomes `vTaskDelay()` once the scheduler is
running and busy-waits only during bring-up.  The USB interrupt is assigned
priority 6 (below `configMAX_SYSCALL_INTERRUPT_PRIORITY`) and never calls a
kernel API; it only fills the CDC rings.

Console diagnostics: `info` prints uptime, heap free/minimum and the DMA
state, `tasks` prints the live FreeRTOS task table (state, priority, stack
high-water mark), `dacdbg`/`dacrate` cover the DAC DMA path, and `battery`
prints the ADC count, pack voltage and capacity estimate.

## Build

From this directory, in the repository's `nix develop` shell:

```sh
make          # build/dso510-custom.{elf,bin,hex,map}
make report   # image size + SHA-256, section sizes, .ramfunc range, free RAM
```

`make report` is the single source of truth for the numbers that change with
every commit.  They are deliberately **not** written into this README or the
docs under `docs/agents/` - if you need them (release notes, review thread,
bug report), run the target instead:

```text
git      : <describe --always --dirty>
image    : build/dso510-custom.bin
size     : NNNNN bytes (0xNNNN)
sha256   : 0000...
sections :   text ... data ... bss ...
ramfunc  : 0x20000...
bss end  : 0x2000...
stack top: 0x20038000
free ram : NNNNN bytes
```

The image is written exactly as linked: it is **not** padded to the stock app
size (`0x45480`).  Neither the vendor IAP loader nor the in-app updater looks
at the image length, so nothing needs the full-size file; the tail of the app
region simply keeps whatever was there before.

Memory is dominated by the 320x240 16-bit framebuffer (~150 KiB), plus the
16 KiB FreeRTOS heap and the task/queue state; `make report` prints the exact
total and what is left.  The linker script reserves
`0x08007000..0x08067000`; the original app uses only up to `0x0804C480`.
The kernel itself costs roughly 10 KiB of flash.

## Flash

The DSO-510 uses FNIRSI's IAP mass-storage loader:

1. Power the scope off.
2. Hold **OK**, then press **Power** to enter IAP mode.
3. Connect USB.  A drive named `IAP` appears.
4. Copy `build/dso510-custom.bin` to the `IAP` drive.
5. Keep the power button held until the transfer finishes, then reboot.

The loader does not require a CRC or signature for the application image (this
is also how the community single-byte patch is loaded).  Keep a copy of the
official `../firmware/stock/APP_DSO-510_V2.0.5_250114.bin` so you can reflash the stock firmware
at any time.

## Updating over USB (no IAP)

The custom firmware can update itself over the USB CDC console.  This does not
touch the vendor bootloader or the settings page.

```sh
# build and upload; port defaults to /dev/ttyACM0
make update PORT=/dev/ttyACM0

# or run the uploader directly
python3 tools/update.py --port /dev/ttyACM0 build/dso510-custom.bin
```

The host sends `update <len> <crc32>`, streams the image, and waits for the
device to acknowledge.  The app:

1. erases a staging area in the W25Q64 at `0x400000`;
2. writes the image there and verifies the CRC32;
3. validates the new vector table (SP/PC in the application region);
4. calls a RAM-resident routine that erases/programs only
   `0x08007000..` (the image, rounded up to the next 2 KiB sector) and jumps
   to the new application.

The bootloader region (`0x08000000..0x08006FFF`) and settings page
(`0x08006000`) are never written.  The staging area is
`0x400000..0x445000` in the W25Q64; this can overwrite files stored there in
the stock IAP volume (the FAT/directory and `Ready.TXT` at the start are not
touched).  If an update is interrupted, hold **OK + Power** to re-enter the
vendor IAP and copy a fresh recovery image.

`flash` should report `JEDEC ID: 0xEF4017`.  The W25Q64 is remapped to SPI3
PC10/11/12 through IOMUX register `0x40010028` bits 24:25; the custom firmware
sets this and resets the W25Q64 after the bootloader's virtual-disk use.

## Flashing without getting stuck

Use `./flash.sh` (or copy manually) and keep **OK held** during the flash and
the automatic reset.  The IAP bootloader checks the button at boot and will
stay in IAP instead of jumping back into the application.  If you miss the
window, either:

- press **K1** to power off, then hold **OK + Power**, or
- use `iap hold` on the serial console.

The 3 s long-press reset escape is not a recovery path here: on this board it
powers the unit off instead of rebooting.

`flash.sh` also warns if the source file was copied read-only; the IAP only
recognises a normal archive-attribute file.

## Library

The reusable API is in `src/dso510/dso510.h` (register map in
`src/dso510/regs.h`, RTOS layer in `src/page/dso510_rtos.h`).  The
implementation is split into:

Board/library layer (`src/dso510/`, headers next to their sources):

- `src/dso510/dso510.c` — clock, GPIO, UART, SPI flash, LCD, keys, PWM,
  power, analog front end
- `src/dso510/buzzer.c` — buzzer on TMR11 CH1 (PB9): tone setup, on/off/beep
- `src/dso510/siggen.c` — signal generator on DAC1/PA4 (TMR6 + DMA2 C3):
  the eight stock waveforms, frequency/amplitude/duty and the DMA supervisor
- `src/dso510/scope.c` — external ADC/oscilloscope capture
- `src/dso510/gui.c` — 320x240 framebuffer: text, rounded boxes, bars,
  plots
- `src/dso510/font.h` + `font_spleen.c` — `gui_font_t` faces and the Spleen
  5x8 (default) / 8x16 (headers) bitmaps, generated by
  `tools/mkfont.py`
- `src/dso510/cal.c` — probe calibration state (board level), applied by
  the capture pipeline
- `src/dso510/battery.c` — battery service: ADC1 channel 13 sampling, pack
  voltage, capacity estimate and the PA8 charger detect
- `src/dso510/update.c` — W25Q staging + CRC32 + RAM programmer

Pages and shared UI state (`src/page/`, headers next to their sources):

- `src/page/dso510_rtos.h` — task layout, `ui_state_t`, page APIs
- `src/page/app_debug.c` — console/scope/house/siggen/GUI tasks,
  `ui_state_t`, status page
- `src/input/input.c` + `input.h` — key input service: scan, debounce, press
  timestamp and the PRESS/RELEASE/CHORD event queue
- `src/page/app_test.c` — interactive test page: button coverage, probe
  calibration, generator loop test + its progress page (`APP_SCREEN_TEST_RUN`),
  and the DAC-driven trigger test

Entry point, kernel glue and console transport (`src/`):

- `src/rtos_time.c` — SysTick/tick hand-over, `millis()`, `delay_ms()`, kernel hooks
- `src/main.c` — bring-up, task creation, console command table
- `src/usb_serial.c` + `third_party/at32usb/` — USB CDC-ACM console

The board library itself is still plain C: `systick_init()`, `millis()` and
`delay_ms()` are the only RTOS-aware calls, and `delay_ms()` behaves the same
before and after `vTaskStartScheduler()`.

A minimal user program is just:

```c
#include "dso510.h"

int main(void)
{
  dso510_init(115200);          /* clock + UART + SPI + keys + LCD + DAC + scope */

  lcd_fill(0x0000);             /* or lcd_color_bars() */
  uart_puts("hello\n");

  uint8_t samples[512];
  if (dso510_scope_capture(samples, sizeof(samples), 100000) == 0) {
    dso510_scope_print_csv(samples, sizeof(samples), dso510_scope_last_rate());
  }

  for (;;) {
    int key = keys_scan();
    if (key) uart_printf("key %d\n", key);
    delay_ms(10);
  }
}
```

Key API groups:

| Header section | Functions |
| --- | --- |
| clock/time | `clock_init`, `systick_init`, `millis`, `delay_ms` |
| GPIO | `gpio_config`, `gpio_set`, `gpio_clear` |
| UART | `uart1_init`, `uart_putc`, `uart_puts`, `uart_printf`, `uart_getc` |
| USB CDC | `usb_serial_init`, `usb_serial_poll`, `usb_serial_putc`, `usb_serial_getc`, `usb_serial_connected`, `usb_serial_shutdown` |
| SPI flash | `spi3_init`, `flash_read_jedec_id`, `flash_read_mid`, `flash_cs` |
| LCD | `lcd_init`, `lcd_fill`, `lcd_color_bars`, `lcd_text_status` |
| keys | `keys_init`, `keys_scan`, `key_is_down` |
| DAC / signal generator | `siggen_init`, `siggen_start`, `siggen_stop`, `siggen_set_wave`, `siggen_set_frequency`, `siggen_set_amplitude`, `siggen_set_duty`, `siggen_snapshot`, `siggen_poll`, `siggen_wave_name`, `siggen_wave_from_name` |
| buzzer | `buzzer_init`, `buzzer_on`, `buzzer_off`, `buzzer_beep(ms)`, `buzzer_is_on` |
| scope | `dso510_scope_init`, `dso510_scope_set_coupling`, `dso510_scope_coupling`, `dso510_scope_coupling_name`, `dso510_scope_capture`, `dso510_scope_find_trigger`, `dso510_scope_print_csv` |
| calibration | `dso510_cal_init`, `dso510_cal_get`, `dso510_cal_set`, `dso510_cal_clear`, `dso510_cal_valid`, `dso510_cal_apply` |
| front end | `frontend_init`, `frontend_set_range`, `frontend_range`, `frontend_saved_range` |
| battery | `battery_init`, `battery_poll`, `battery_snapshot`, `battery_voltage_mv`, `battery_percent_estimate`, `battery_charging`, `battery_read`, `battery_mv`, `battery_adc_mv`, `battery_percent`, `battery_percent_charging`, `battery_selftest` |
| GUI | `gui_init`, `gui_clear`, `gui_pixel`, `gui_fill_rect`, `gui_frame`, `gui_fill_round_rect`, `gui_round_frame`, `gui_round_frame_thick`, `gui_round_rect`, `gui_char`, `gui_text`, `gui_printf`, `gui_char_font`, `gui_text_font`, `gui_printf_font`, `gui_text_width`, `gui_text_width_font`, `gui_bar`, `gui_plot`, `gui_flush` |
| power | `power_off`, `system_reset` |

## USB CDC console

The console is available on the device's USB port as a standard CDC-ACM virtual
COM port, so no USB-TTL adapter is needed:

```text
Linux:   /dev/ttyACM0, 115200 8N1
USB ID:  2e3c:5740  Artery AT32 Virtual Com Port
```

```sh
picocom -b 115200 /dev/ttyACM0
# or
screen /dev/ttyACM0 115200
```

The implementation uses the AT32 USB device stack (`third_party/at32usb/`) with
the HICK 48 MHz clock and IRQ 20.  USART1 on PA9/PA10 remains active in
parallel, so either console works.

One quirk of the vendor stack (present in the bare-metal build too): while the
boot banner is still being transmitted, the CDC RX path can report a phantom
packet, so a command typed in the first second after boot may be prefixed with
junk bytes.  It is cosmetic — `tools/update.py` drains the banner and waits for
the `>` prompt before sending anything.

## Entering IAP from the serial console

The vendor bootloader is the AT32 MSC-IAP demo.  It boots the application only
when the OK key (PD13, mask bit in `GPIOD.IDT`) is **not** held; otherwise it
stays in IAP.  The word at `0x08006800` (`0x41544B38`) is only written after a
successful upgrade to mean "upgrade complete" — it is **not** the boot
decision, and clearing it does not keep the bootloader in IAP.

There is therefore no purely software path into IAP.  The console only offers
help:

```text
iapflag      -> IAP flag @0x08006800 = 0x41544B38
iap hold     -> prompt, wait 2 s, drop USB, reset (hold OK through the reset)
```

Software attempts to drive PD13 low and jump into the bootloader fail because
the bootloader's GPIO init writes the set/reset register and drives PD13 high
again.  Use **OK + Power** (or `iap hold` while holding OK) instead.

## GUI / text

`src/dso510/gui.c` keeps a full 320x240 16-bit framebuffer in SRAM.  Drawing is
clipped, cheap and blocks whole: rectangles become pixel runs, a glyph is
painted row by row as alternating fg/bg runs, and rounded corners are a few
spans per row.  `gui_flush()` pushes the whole buffer to the XMC 8080 bus.

Text uses the Spleen bitmap fonts (`src/dso510/font_spleen.c`, generated by
`tools/mkfont.py`): `gui_font_small` is Spleen 5x8 (5 px advance, 8 px line
height) and the default, `gui_font_big` is Spleen 8x16 for headers and large
values.  Both are indexed by the full byte range 0x00..0xFF and can be scaled
by 1..4.  Text is opaque: the glyph cell is filled with the background colour,
so `bg` must match what is underneath.

```c
gui_init();
gui_clear(0x0000);
gui_round_rect(2, 2, 316, 22, 7, 0x0339, 0x001F);        /* header bar */
gui_text_font(10, 5, "DSO-510 RTOS", 0xFFFF, 0x001F, 1,
              &gui_font_big);
gui_text(8, 34, "Flash", 0x8410, 0x0000, 1);
gui_printf_font(80, 30, 0xFFFF, 0x0000, 1, &gui_font_big,
                "%06lX", id);
gui_bar(8, 100, 120, 8, pct, 100, 4, 0x07E0, 0x2104);    /* battery */
gui_plot(2, 140, 316, 95, 8, 0x4208, samples, count, lo,
         hi, 0x07FF, 0x0000);
gui_flush();
```

The corner radius is in pixels: `0` gives a plain rectangle, anything
`>= min(w, h) / 2` a capsule.  `gui_round_frame_thick()` draws a thicker
outline that keeps its width around the arc.

Regenerating the fonts (BDF files from <https://github.com/fcambus/spleen>,
version 2.3.0 - the checksums of the inputs are in `tools/mkfont.py`; the
generated source is committed, so a normal build needs neither the BDF files
nor a host compiler):

```sh
cd custom-fw
python3 tools/mkfont.py spleen-5x8.bdf spleen-8x16.bdf > src/dso510/font_spleen.c
git diff --stat src/dso510/font_spleen.c
```

`tools/gui_preview.py` draws a library sample screen with the host compiler
and saves it as a PNG, so the geometry and the fonts can be checked without
the scope.

The demo's on-screen page shows:

- uptime
- W25Q64 flash ID
- charger/USB state
- last key (button name: `--` before any press, then `PWR`, `RUN`, `UP`,
  `DOWN`, `MODE`, `AUTO`, `RIGHT`, `OK`, `LEFT`)
- battery capacity (%), pack voltage
- DAC/DMA state
- scope rate, sample count, min/max and trigger index
- a continuously updated waveform preview on a fixed vertical scale (the
  scope task captures on its own while this page is visible; `scope live off`
  freezes it on the last capture)

`lcd` on the serial console re-initialises the panel and redraws this page.

## Scope over serial

The scope front end is free-running:

```text
PB0..PB7  external ADC data bus (input)
PB8       TMR4_CH3 sample clock output
PA0       EXINT0 trigger input (stock firmware has a handler but never arms it;
          see ../docs/notes/trigger.md)
DMA1 C7   GPIOB.IDT -> memory, 8-bit, TMR4 overflow request
```

The sample rate is `240 MHz / ((div+1) * (pr+1))`.  `dso510_scope_capture()`
chooses the dividers automatically.  The demo uses a software trigger: it
captures a buffer and `dso510_scope_find_trigger()` locates the first rising
edge through mid-scale.

Console commands:

```text
scope 512 100000     capture 512 samples at 100 kHz, print CSV
scope 1024 10000     capture 1k samples at 10 kHz
scope                defaults to 512 samples at 100 kHz
scope live           status-page preview state (on, 15 Hz, capture count)
scope live off       stop the preview, keep the last capture on screen
scope live 20        preview at 20 Hz (1..30, ~26 Hz is the ceiling)
selftest             run clock/flash/keys/battery/scope/DAC checks
test                 switch the LCD to the interactive test page
```

While the status page is the visible one, the `scope` task captures on its own
(`app_scope_live_set()`, `APP_SCOPE_LIVE_DEFAULT_HZ` = 15 Hz) and publishes the
result, so the waveform and the numbers around it track the probe without a
command.  The preview uses the count/rate of the last capture request (512
samples at 100 kHz after boot, `scope 1024 10000` switches it to 1k/10 kHz),
periods the ADC at 1..30 Hz and pauses on the test pages (they need the ADC for
their own captures) and for 2 s after an explicit request, so `scope` prints
the capture it asked for.  `scope live` also reports how many preview captures
ran and the return code of the last one, which is how a stalled preview shows
up.

One live update is one complete page draw plus one framebuffer flush, which
takes about 10 ms on this board (`info` prints `redraw: <frames>, <avg> ms
avg, <max> ms max`), so the default 15 Hz costs ~15 % of the core and the preview tops out
around 26 updates/s (`scope live 30`).  The plot has a **fixed vertical range**,
never auto-scaled to the capture: 0..255 raw counts, or plus/minus half of
`full_scale_mv` once the probe is calibrated (the caption prints the range in
use).  An idle input is therefore a flat line in the middle instead of a
screen full of noise, and the trace does not jump between captures.

Example capture output (raw counts when no calibration is applied, millivolts
once one is):

```text
# capture ok count=512 rate=100000Hz trigger=44 unit=mV
# scope count=512 rate=100000Hz min=-1500 max=1681 unit=mV
index,mv
0,1373
1,1392
...
```

Plot it from the host with `tools/scope_plot.py`:

```sh
python3 tools/scope_plot.py /dev/ttyUSB0
python3 tools/scope_plot.py /dev/ttyUSB0 --samples 1024 --rate 10000 --save cap.csv
```

## Demo / self-test

The demo image is the test harness for the library:

- `selftest` checks the clock tick, W25Q64 ID, charger input, battery voltage,
  the capacity table, key inputs, a 256-sample scope capture and the DAC/DMA
  state.
- `info` reports the current key, charger, battery and DMA state.
- `battery` prints the raw ADC count, ADC-pin voltage, pack voltage, the pack
  range since boot, the rest-voltage estimate and capacity, and charger state.
- `lcd` re-initialises the panel and redraws the status page.
- `keys` prints the raw state of all nine buttons (`PWR`, `RUN`, `UP`, `DOWN`,
  `MODE`, `AUTO`, `RIGHT`, `OK`, `LEFT`).
- `flash`, `sine on|off`, `off`, `tasks` exercise the remaining blocks.
- `shot` streams the framebuffer as raw RGB565 over USB CDC;
  `tools/screenshot.py` turns it into a PNG (`python3 tools/screenshot.py
  --port /dev/ttyACM0 -o page.png`).  The 153600-byte payload is USB only, so
  the USART1 mirror at 115200 does not stall the console for 13 s.

## Interactive test page (`test`)

The status page is read-only.  For a human in the loop there is a second page,
reached with the `test` console command and left with `test exit`; the header
then reads `DSO-510 TEST`.  It is driven by the physical buttons, so it needs
no console at all once it is up - **MODE + OK** flips between the status page
and the test page in both directions (the second key of the pair is the chord,
so holding MODE and pressing OK never advances the calibration).

```text
Buttons           4x2 grid of RUN UP DOWN MODE / AUTO RIGHT OK LEFT.  PWR is
                  left out on purpose: pressing it powers the device off.  A
                  button is green once it has been seen, and its frame lights
                  up while it is held.  "8/8" means every test button reached
                  the event queue through the `input` task.
Probe calibration Hook the probe to the CAL output and **hold OK for ~2 s**.
                  A short tap only marks the button as seen.  The input task
                  reports the press edge and its timestamp; the console task
                  runs the test once that press has been down for
                  `KEY_HOLD_MS` (once per press, so holding longer does not
                  repeat it).  The
                  measurement
                  sweeps the ten front-end range codes, keeps the most
                  sensitive range that still has headroom to the ADC rails,
                  measures the peak-to-peak count of the calibration signal
                  and reports the probe-referred gain and the full scale at
                  that range.
Loop test         Wire the generator output (PA4) into the probe input and
                  **hold RUN the same way**.  For each of the eight waveforms
                  the page programs the generator at 1 kHz / 2900 mVpp,
                  captures the
                  result through the scope path and checks every shape number
                  against that waveform's own window in `s_loop_cases`:
                  peak-to-peak amplitude, duty (square/sink are checked
                  against the duty they were programmed with), mid-level
                  crossings, the period between upward crossings (the
                  generator frequency as the ADC sees it), the share of flat
                  steps and of samples in the bottom/top quarter, the number
                  of occupied level bins and a rising-step ratio for the
                  sawtooth.  Crossings use a Schmitt band, so noise does not
                  invent extra ones.  A failure names the check that broke
                  (`sine FAIL (crossings out of window)`) in the console line
                  and in `test report`.  On the test page itself the loop
                  test is a single summary line (`Loop test PASS 8/8`, `FAIL
                  n/8` or `cancelled n/8`, plus "N p-p" of the last capture);
                  the per-waveform checklist lives on the loop-test page and
                  in `test report`.  The test parks and restores the probe
                  calibration, the front-end range and the generator settings.
Trigger test      **Hold DOWN ~2 s** (or `test trig`) with the generator
                  output wired into the probe input.  The page programs the
                  generator to a square wave (1 kHz, 20 % high) and feeds the
                  capture through the same trigger detection the scope task
                  uses (`dso510_scope_find_trigger()`), so here the DAC is the
                  trigger source.  It checks that a rising edge is found at
                  all, that the next one is exactly one period later (100
                  samples at 100 kHz), that the falling edge follows one high
                  time later (20 samples) and that a level above the top or
                  below the bottom of the waveform finds nothing - i.e. the
                  level really is used.  The level comes from the capture
                  itself (mid of min/max) because the front end is AC coupled.
                  Result: `Trigger test PASS` plus `rise`, `fall`, `period`,
                  `high`, `level` and the swing, or `FAIL` naming the check.
                  The trigger *index* is not checked for repeatability: the
                  capture is free-running, so the record starts wherever the
                  arming lands and the crossing moves between captures (making
                  the record start on the trigger is the TMR12/EXINT0 work in
                  `docs/notes/trigger.md`).
Loop test page    Starting the loop test switches the LCD to a page of its
                  own (header still `DSO-510 TEST`): one row per waveform with
                  `ok` / `no` / `...`, the failing check named next to a red
                  row, the running case highlighted, and the count that
                  matters afterwards - **"X/8 passed"** - in the title line.
                  The console task is inside the run, so this page is the only
                  thing that shows progress; the run redraws it after every
                  case.  When it ends the page stays until **OK is pressed**,
                  which returns to the test page (its checklist keeps the same
                  results).  **Pressing OK while it runs cancels** the run:
                  the cases already measured keep their verdicts and the
                  generator, front-end range and probe calibration are restored
                  exactly as after a complete run (console: `loop test
                  cancelled, N/8 waveforms measured`), after which the page
                  returns to the test page by itself - a cancel is an abort and
                  does not park you on a results page.  A press is enough
                  because a complete run is shorter than the 2 s `KEY_HOLD_MS`
                  (eight cases of `LOOP_SETTLE_MS` plus one capture each, about
                  a second), so a 2 s hold could only ever arrive after the last
                  case; the run also checks the held OK itself, which is what
                  stops a run that drags (missing probe, capture timeouts).
                  The OK press that closes the page cannot fall
                  through to the probe calibration: the hold that belongs to it
                  is swallowed for 2.5 s.
```

Console side of the same page:

```text
test                 show the test page (or print its results if active)
test exit            back to the status page
test reset           clear button coverage and the calibration results
test cal             re-arm the wizard ("hook the probe to CAL")
test report          print the button, loop-test and calibration results
                     (also from the loop-test page: `screen : loop test
                     (progress)`, `cancelled` shown when a run was aborted)
test ref [mVpp]      amplitude of the CAL signal (default 3000 mVpp); a done
                     calibration is invalidated when it changes
test key <n>         inject a button press (2..9) through the test-page path;
                     `test key 2` starts the loop test (and its progress
                     page), `test key 4` runs the trigger test, `test key 8`
                     closes the progress page again
test trig            run the trigger test (same path as holding DOWN)
                     (scripted testing, no hands required).  An injected
                     RUN/OK has no pin to hold, so it acts as a completed
                     hold and starts the test immediately.
```

Where the calibration lives: it is **board-level state**, not part of the UI.
`src/dso510/cal.c` owns one `dso510_cal_t` (valid flag, front-end range, bias,
measured peak-to-peak counts, reference amplitude, uV/count, full scale,
timestamp) behind a small mutex.  The capture pipeline applies it, so every
consumer of `scope_view_t` - the status page, `scope`, `selftest`, the CSV dump
- gets probe-referred millivolts and none of them needs to know calibration
exists:

```text
scope task:  dso510_scope_capture()   raw 8-bit DMA buffer
             dso510_cal_get()         snapshot; lock held for the copy only
             dso510_cal_apply()       raw counts -> mV, lock released
             app_ui_lock()            publish, lock held for the copy only
```

`cal` prints that state, `cal clear` drops it (captures go back to raw counts).
The test page only drives the *measurement* and keeps its own state machine in
`ui_state_t.test`; the numbers it shows come from the snapshot the gui task
mirrors into `ui_state_t.cal` once per redraw.

The measurement: the CAL output is a 1 kHz square wave, so the wizard measures
amplitude, not a DC level (the analog front end is AC coupled and biased at
mid-scale, which is why an earlier version of this page - two DC steps, "0 V"
then "3.3 V" - could never succeed; see the front-end note below):

```text
pp_counts    = max - min of 512 samples at 100 kHz (first samples skipped)
mv_per_count = ref_mvpp / pp_counts                      (probe referred)
full scale   = mv_per_count * 255                        (mV at that range)
```

A step is reported `PASS` when `pp_counts >= 8` and the chosen range is not
clipped (`pp_counts <= 200`, i.e. ~10 % headroom).  The wizard clears the old
calibration before sweeping (so the sweep sees raw counts) and restores it if
the new measurement fails.

Range codes and the values measured on hardware with a probe on the CAL output
(same 1 kHz square, counts p-p at 100 kHz):

```text
code  0   1    2   3   4    5    6   7   8   9
pp   81  173  35  17   9  165   84  42  18   9
```

So there are five attenuation steps (about a factor of two each), each
available in two banks (PC4 high/low).  `frontend [n]` selects a code by hand
and prints the switch state; the default after boot comes from the stock
settings page (`0x08006000 >> 16`).

Input coupling is separate from the range and lives in `src/dso510/scope.c`:
PC5 driven low is AC (the factory setting and what `dso510_scope_init()`
selects at boot), driven high is DC.  `coupling [ac|dc]` prints/sets it; the
stock app's `Coupling: AC/DC` item and its saved byte at `0x08006001` do the
same thing.  PC5 must be a push-pull output (the stock boot code configures it
that way): an input pull is too weak to move the switch.  The probe calibration
and the test page save the coupling, force AC and restore it.  The stored
calibration bias is the AC-coupled mid-scale level, so `coupling dc` keeps the
same mV conversion and its zero stays the AC baseline - calibrated mV readings
are an AC-mode feature.

### Analog front-end note

The input divider is switched by four pins that the firmware drives through
their *pull direction* (the switch inputs are high impedance): PC4, PE6, PE5
and PE4.  The stock app does this in `FUN_08008834`; the
custom firmware ignored it at first, which left the front end unconfigured and
the ADC input floating - captures were noise near the bottom of the range and
no probe signal ever arrived.  `frontend_init()` in `src/dso510/dso510.c` now applies
the stock table (recovered from `FUN_08008834`) at boot.

Every key edge is printed by the console task - `KEY OK down (t=8123 ms)` and
`KEY OK up (held 1412 ms)` - so the input path and the LCD grid can be checked
against each other, and how long a press lasted is visible without a scope.
The test page is drawn from `ui_state_t` under the ui mutex, so the GUI task keeps
redrawing while the console task performs the calibration captures.

## Buttons

Nine buttons, scanned as nine plain GPIO inputs (the top wheel is three keys,
not an encoder):

```text
        top edge:   LEFT < ( OK ) > RIGHT      codes 9, 8, 7

        front:      +----------------+  AUTO       code 6   PD13
                    |                |  MODE       code 5   PC6
                    |    screen      |  UP         code 3   PC7
                    |                |  DOWN       code 4   PC8
                    +----------------+  RUN        code 2   PC9
        PWR (code 1, PD2)  bottom left of the screen
```

The stock short-press codes are 1..9; the stock long-press codes 0x0A..0x0E
exist only for `PWR`, `RUN`, `MODE`, `AUTO` and `OK`.  `key_name()` in
`src/dso510/dso510.c` maps a code to the printed legend (`PWR`, `RUN`, `UP`, `DOWN`,
`MODE`, `AUTO`, `RIGHT`, `OK`, `LEFT`, or `--` before the first press) and the
updater/housekeeping code keeps using the numeric codes internally.

## Power off

Press **PWR** (K1, the small black notch at the bottom left of the screen,
PD2) once.  PD2 is wired as **EXINT2** (falling edge, NVIC IRQ 8, priority
0), so the shutdown runs from the interrupt handler, not from a task: it
turns off the PWM outputs, blanks the LCD, stops the DAC, and drives **PD3**
low within microseconds.  PD3 is the power-hold / system-enable line: the
stock `shutdown_or_poweroff()` at `0x0801B806` clears it and then halts.

The EXINT line is armed by the `input` task only after the pin has been
seen released for 20 ms, so holding PWR while powering the unit on does not
immediately power it off again.  The console `off` command uses the same
register-only shutdown path.

If the unit does not actually lose power, PD3 is not the latch on your board;
use the hardware power button long-press or disconnect the battery.

## Battery

The pack is measured through the divider on **PC3 = ADC1 channel 13**, the
same channel the stock power monitor (`FUN_08009408`) uses:

```text
PC3       ADC1_IN13, 12-bit, 3.3 V nominal reference (VDDA), 239.5 cycles
sequence  one conversion, OSN1 = channel 13, ordinary group, software trigger
ADCDIV    CRM_CFG ADCDIV = 2 -> PCLK2 / 6 = 20 MHz ADC clock
owner     RTOS `house` task, one sample per second
```

`battery_read()` returns the raw count, `battery_mv()` scales it to pack
millivolts and `battery_percent()` applies the capacity table recovered from
the stock monitor (4.06 V -> 100 %, 3.98 -> 90, 3.92 -> 80, 3.87 -> 70,
3.82 -> 60, 3.79 -> 50, 3.77 -> 40, 3.74 -> 30, 3.68 -> 15, below -> 5).
`battery_selftest()` checks both sides of every threshold plus the scaling end
points, and `selftest` runs it.

The whole service lives in `src/dso510/battery.c` (`battery.h`): the ADC and
the PA8 charger detect are only touched from there.  The ADC owner task (the
RTOS `house` task) calls `battery_poll(millis())`, which keeps the 1 s cadence
and publishes a snapshot; everything else reads it with `battery_snapshot()`,
`battery_voltage_mv()`, `battery_percent_estimate()` and
`battery_charging()` (`battery_charging()` is a live read of PA8, the snapshot
keeps the state that was in effect when the sample was taken).

The table only describes a pack **at rest**.  With the charger attached the
pack terminal voltage jumps about 0.1 V (measured on this unit) before any
charge has gone in, and the table steps are 30-60 mV, so a capacity derived
from the live voltage leapt by tens of points the moment USB was plugged in.
`battery_percent_charging()` while the sampled `charging` flag is set: it
applies the same table to `pack_mV - BATTERY_CHARGER_OFFSET_MV` (100 mV,
`src/dso510/battery.h`), i.e. to the estimated rest voltage.  Plugging and
unplugging no longer moves the percentage; the reported pack voltage stays the
real measurement and `battery` prints the rest estimate on its own line so the
two can be compared.  Refine the offset by reading `battery` with the cable in
and out: `offset = pack(charging) - pack(at rest)`.

The stock monitor scales the count as `raw * 3.3 / 4095 * 2` - the compiler
emits `__aeabi_dadd(x, x)` after the multiply - i.e. it assumes a 2:1 divider
and a 3.3 V reference (6.6 V full scale).  That reads about 8 % high on this
board: a fully charged pack reads raw ~2770, which the stock scale would call
4.47 V.  The constant is therefore measured, not assumed:

```c
/* src/dso510/battery.h */
#define BATTERY_FULLSCALE_MV 6200u   /* pack mV at raw == 4095 */
```

With the charger idle (PA8 high, pack at rest) the count sat at ~2770 and a
full 1S Li-ion is 4.20 V, so `4095 * 4200 / 2770 = 6210 mV`.  To refine it with
a multimeter, read `battery` and rebuild with
`BATTERY_FULLSCALE_MV = pack_mV * 4095 / raw`.  A wrong constant only shifts
the reported voltage/capacity; it cannot damage anything.

```text
> battery
battery  : raw=2757 adc=2222 mV pack=4174 mV
range    : raw 2753..2761 -> pack 4168..4180 mV (since boot)
capacity : 100% (sampled 991 ms ago)
rest     : 4174 mV (pack at rest, capacity from pack)
charger  : no
scale    : 6200 mV full scale (BATTERY_FULLSCALE_MV), charger offset 100 mV
```

`range` is the min/max of every sample since boot, which makes the divider
calibration easy: with the charger off the pack voltage settles lower, so the
range shows both ends without extra probes.

`charger` is PA8, active low.  On this unit it reads `no` while USB is still
attached once the pack is full - the pin follows the charger's "charging"
state rather than raw VBUS presence.

### Hardware test

`tools/test_battery.py` drives the USB CDC console and checks the whole path:
conversions, formulas, capacity table, sample freshness, min/max, the
`info`/`selftest`/`tasks` agreement, and that no RTOS fault was printed.  It
can flash the image first and follows the device through re-enumeration:

```sh
python3 tools/test_battery.py --port auto                       # test only
python3 tools/test_battery.py --port auto --flash build/dso510-custom.bin
python3 tools/test_battery.py --port auto --expect absent       # pre-flash build
```

## Serial console

The USB CDC port is the primary console: `/dev/ttyACM0`, 115200 8N1.  USART1
is also available on **PA9 TX / PA10 RX** if a 3.3 V USB-serial adapter is
connected.  For USART1, connect a 3.3 V USB-serial
adapter:

```text
adapter RX -> PA9
adapter TX -> PA10
adapter GND -> scope GND
```

The firmware prints a banner, the flash IDs and key events.  Commands:

```text
help        command list
info        uptime, last key, charger, battery, DMA, heap state
tasks       FreeRTOS task table (state/prio/stack high-water)
flash       read W25Q64 JEDEC/MID
keys        raw state of each button (PWR..LEFT), read straight from the pins
keys flush  drop queued input events (press/release/chord)
key         debounced/fake key state from the input service
key press|release|tap <n|name>  inject a fake edge (PWR refused)
key chord   inject MODE+OK (release both afterwards)
lcd         re-init LCD and redraw the status page
update      stage and program a new app image (used by tools/update.py)
sine on     start the generator (alias for 'siggen sine')
sine off    stop the generator (alias for 'siggen off')
siggen      print the generator state (off after boot)
siggen on|off  start / stop the output
siggen <wave> [hz] [mVpp] [duty]
            configure and start; wave is one of
            sine square full revstep saw half lorentz sink
buzzer off  silence the buzzer
scope [n] [hz]  capture external ADC and print CSV
scope live [on|off|hz]  continuous status-page preview (15 Hz default)
battery     battery voltage, capacity, charger state
selftest    run peripheral checks
test        interactive test page: buttons + probe calibration
test exit   leave the test page (also: reset/cal/report/ref <mVpp>/key <n>)
frontend [n]  select the analog front-end range code 0..9
coupling [ac|dc]  input coupling (AC at boot; DC is the stock app's other mode)
shot        stream the framebuffer as raw RGB565 (tools/screenshot.py)
off         power off (PD3 low)
iap hold    prompt, reset after 2 s (hold OK through the reset)
iapflag     show the bootloader upgrade flag
dump [a] [n]  hex dump internal flash
dacdbg      dump TMR6/DAC/DMA2 registers (diagnostic)
dacrate     measure the DAC DMA request rate (expect ~100 kHz)
locktest    PD13 GPIO write-protect diagnostic
```

`iap hold` drops the USB D+ pull-up, resets, and expects you to hold **OK** so
the bootloader stays in IAP.  Holding any key except K1 for 3 seconds runs the
long-press reset escape (the console task sees the press pass `KEY_LONG_MS`).
On this board the soft reset releases PD3, so that escape powers the unit off
instead of re-enumerating - press PWR to bring it back.  Two exceptions never
run it: MODE+OK, which is the status/test page toggle, and any key on the test
page, which exists to exercise the buttons and holds RUN/OK to start a test.

### Fake input (`key`)

`key press|release|tap <n|name>` and `key chord` post synthetic edges through
the input service, so the status page, the MODE+OK page switch and the
hold-to-start tests can be exercised without hands on the buttons.  `key`
prints the debounced state (injected keys included); `keys` stays the raw pin
state.  PWR cannot be injected (PD2 is EXINT2 and powers the scope off).

```sh
python3 tools/fake_keys.py --port auto tap OK
python3 tools/fake_keys.py --port auto chord
python3 tools/fake_keys.py --port auto "hold RUN 2.2"   # test page: loop test
python3 tools/fake_keys.py --port auto --file sequence.txt
```

A hold is a press, a wait and a release; the console's normal 2 s/3 s policy
applies.  On the status page a hold of 3 s or more runs the long-press reset
escape, which powers the unit off on this board, so the tool warns.  A bare
`press` is released when the tool exits; use `--keep-down` to leave it down
across invocations (and `release`/`tap` to recover).  `sequence.txt` has one
action per line (`tap`, `press`, `release`, `hold`, `chord`, `wait`, `status`,
`raw`).

## LCD note

The XMC data/control pin mux is configured explicitly by `lcd_init()`:

- `GPIOD` mask `0xC703` (PD0,1,8,9,10,14,15)
- `GPIOE` mask `0xFF80` (PE7..PE15)
- `GPIOD` mask `0x08B0` (PD4,5,7,11)

These are the same three `gpio_init()` calls the stock app makes in `main`
(`0x0802952E`, `0x0802954A`, `0x08029574`).  They are easy to miss because the
stock app builds the pin masks with ARM `strd` instructions.  Without this mux
the panel stays white on a cold boot even though the IAP bootloader may have
left the bus working for the first boot after a flash.

The panel init sequence and XMC timing are copied from the stock app
(`main` at `0x080296CC..0x08029840`).  The panel is treated as 320x240,
16 bpp, landscape (`MADCTL = 0x60`).  If your panel uses a different
controller, adjust `lcd_init()`.

## Signal generator note

The generator lives in `src/dso510/siggen.c` (`siggen.h`); it owns DAC1, TMR6
and DMA2 channel 3.  The path is TMR6 -> **DMA2 channel 3** -> DAC1 (PA4): the
timer update walks a 100-entry table in loop mode, so

```text
f_out = 240 MHz / (DIV + 1) / (PR + 1) / 100
```

`timer_from_hz()` keeps `PR = 1` whenever the prescaler fits (the stock app
does the same for f >= 20 Hz) and searches for an exact divisor pair below
that, so 1 Hz really is 1 Hz.  The eight waveforms are the stock menu entries
(`Sine Wave`, `Square Wave`, `Full Wave`, `Reverse Step Wave`, `Sawtooth wave`,
`Half-wave`, `Lorentz waves`, `Sink Pulse`), synthesised at runtime from one
unit sine table:

```text
sine      bipolar sine (default, 1 kHz, 2900 mVpp)
square    bipolar square, duty = high time        (default 50 %)
full      full-wave rectified sine, bottom-referenced
revstep   descending 4-level staircase
saw       linear ramp, -half .. +half
half      half-wave rectified sine, bottom-referenced
lorentz   one narrow Lorentzian peak per period, bottom-referenced
sink      narrow pulse on the bottom rail, width = duty
```

Amplitude is peak-to-peak inside the DAC's 0..3300 mV window; the rectified and
pulse shapes sit on the bottom of that window because they are not
symmetrical.  Duty only affects `square` and `sink`.

Two details that were wrong until they were measured on hardware:

- TMR6 must enable its overflow DMA request (`TMR6->iden` bit 8, OVFDEN).
  Without it the timer runs but never requests a transfer.
- DAC1 is **hard-wired** to DMA2 channel 3.  The flexible request mux
  (`DMA_SRC_SEL1` bit 24) must therefore stay *off* for DMA2: with it on, the
  channel follows the mux instead and no request id (checked: all 256) makes
  the counter move.  This is the opposite of the scope path, which *requires*
  flexible mode on DMA1 C7 (TMR4 overflow, id `0x4F`).

**The output is off after boot.**  `siggen_init()` during bring-up only clocks
the DAC/DMA2 and synthesises the default 1 kHz sine into the table; TMR6 stays
stopped and PA4 stays silent - that keeps a fault in the generator path away
from USB enumeration, and the stock device does not drive PA4 either.  The
output starts when something asks for it: a console command (`siggen <wave>`,
`siggen on`, `sine on`) or the test page's loop test, which enables it per case
and restores the previous state afterwards.  `siggen off` / `sine off` stays in
effect until the next reboot: the settings are RAM-only, there is no saved
on/off state.  `dacdbg` and `dacrate` also restore the on/off state they found.

Using the generator takes a task: `siggen` (prio 2, 1 KiB) calls
`siggen_poll()` every 20 ms, which is what notices that the DMA stopped moving
samples.  It then stops TMR6, switches the DAC to direct writes and steps the
table from software (the old house-task fallback), and publishes the result as
`ui_state_t.dma_ok`, which `info`, `selftest` and the status page show
(`off` / `running` / `software`).  The console can retune the generator at any
time (`siggen square 1000 2900 50`, `siggen off`, `siggen sine`); the setters
take the module's own mutex and re-program the table/timer/DMA immediately.

`info` shows the live state (`dma: off` until the output is started);
`selftest` does not depend on that: when the generator is stopped it starts it,
checks that DMA2 C3 moves samples and puts the output back ("dac dma : PASS
(probed)").  `dacrate` times a one-shot 64K transfer to report the request rate
(it should match the TMR6 update rate, ~100 kHz).  `dacdbg` prints the
TMR6/DAC/DMA2 registers.

Loopback test without extra gear: wire the generator output (PA4) to the probe
input and capture it with the scope:

```text
frontend 1                 # most sensitive range that still has headroom
coupling ac                # AC is the default; `coupling dc` = stock DC mode
siggen sine 1000 2900      # start it: scope 512 100000 -> ~136 counts p-p
siggen square 1000 2900 20 # captured high time is exactly 20 %
siggen saw 1000 2900       # one rising ramp per period
siggen off                 # p-p collapses to the noise floor
```

The front end is AC coupled by default (`coupling dc` selects the stock app's
other mode; the trace then carries the input's DC level as well), so this
measures amplitude, shape, duty and frequency (not the DAC's 1.65 V midpoint).
The DAC output is unbuffered
(`D1OBDIS`, as in the stock app), which delivers ~78 % of the programmed
amplitude into the front end; enabling the internal buffer halves it, so leave
`D1OBDIS` set.

## Safety

- This is not an official FNIRSI image.
- The vendor bootloader (`0x08000000..0x08006FFF`) and settings page
  (`0x08006000..0x080067FF`) are **read-only**.  Never erase or program them.
- The in-app updater writes only the application area
  (`0x08007000..0x0804C480`, plus the final 2 KiB sector containing the image
  end).  It does not touch the bootloader or settings.
- It never enables the watchdog or writes option bytes.
- Keep `../firmware/stock/APP_DSO-510_V2.0.5_250114.bin`; reflash it through the vendor IAP
  (OK + Power) to recover.
