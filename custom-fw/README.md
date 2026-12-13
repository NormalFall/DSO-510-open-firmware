# DSO-510 custom firmware

A small, bare-metal firmware for the FNIRSI DSO-510 (AT32F403AVGT7).  It is
linked at the application base `0x08007000` and is meant to be loaded by the
vendor IAP bootloader, exactly like the official `APP_DSO-510_V2.0.5` image.

**Hardware status:** verified on a DSO-510.  Cold boot now initialises the
XMC pin mux and the LCD correctly, and K1 powers the unit off via PD3.

The firmware is a **peripheral explorer / test image**, not a replacement
oscilloscope application.  It exercises the hardware map recovered in
[`../docs/notes/peripheral-layout.md`](../docs/notes/peripheral-layout.md):

| Function | Implementation |
| --- | --- |
| Clock tree | HEXT 8 MHz -> PLL 240 MHz, AHB 240, APB1/APB2 120 |
| Debug console | USB CDC-ACM (`/dev/ttyACM0`, 115200 8N1) and USART1 PA9/PA10 |
| SPI flash | W25Q64 on SPI3 (PC10/11/12, CS PD12), reads JEDEC + MID |
| LCD | ST7789-class 320x240 panel through XMC bank1; text UI + waveform preview |
| Backlight / PWM | best-effort copy of `FUN_08019F38` (TMR9 CH1/CH2, TMR11 CH1, TMR14 CH1) |
| Keys | 9 keys on PB13/14/15, PC6/7/8/9, PD2/PD13; prints short-press codes 1..9 |
| Signal generator | DAC1 on PA4, TMR6 + DMA2 channel 3, 1 kHz sine |
| Power | charger/USB detect on PA8; K1 (PD2) powers the unit off by driving PD3 low |
| Scope | external ADC bus PB0–PB7, PB8 = TMR4_CH3 clock, DMA1 C7, software trigger |
| Buzzer | TMR11 CH1 (PB9), silent by default; `buzzer off` / `buzzer_beep()` |

## Build

From this directory, in the repository's `nix develop` shell:

```sh
make
```

Outputs:

```text
build/dso510-custom.elf
build/dso510-custom.bin          <- raw image (26,180 bytes = 0x6644)
build/dso510-custom.hex
build/dso510-custom.map
```

The image is written exactly as linked: it is **not** padded to the stock app
size (`0x45480`).  Neither the vendor IAP loader nor the in-app updater looks
at the image length, so nothing needs the full-size file.  The tail of the app
region (`0x0800D644..0x0804C480` for the current build) simply keeps whatever
was there before.

The image is about 25 KiB.  The linker script reserves
`0x08007000..0x08067000` for the application; the original app uses only up to
`0x0804C480`.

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
   `0x08007000..0x0800D800` (the image, rounded up to the next 2 KiB sector)
   and jumps to the new application.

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
- hold **OK**, then hold any other key for 3 seconds to reset (or send `iap`
  on the serial console).

`flash.sh` also warns if the source file was copied read-only; the IAP only
recognises a normal archive-attribute file.

## Library

The reusable API is in `include/dso510.h` (register map in
`include/dso510_regs.h`).  The implementation is split into:

- `src/dso510.c` — clock, GPIO, UART, SPI flash, LCD, keys, DAC, PWM, power
- `src/dso510_scope.c` — external ADC/oscilloscope capture
- `src/dso510_gui.c` + `src/font5x7.c` — 320x240 framebuffer, text, bars, plots
- `src/usb_serial.c` + `third_party/at32usb/` — USB CDC-ACM console

A minimal user program is just:

```c
#include "dso510.h"

int main(void)
{
  dso510_init(115200);          /* clock + UART + SPI + keys + LCD + DAC + scope */

  dso510_lcd_fill(0x0000);      /* or lcd_fill() / lcd_color_bars() */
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
| DAC | `dac_init`, `dac_start`, `dac_stop`, `dac_dma_running` |
| buzzer | `buzzer_off`, `buzzer_beep(ms)` |
| scope | `dso510_scope_init`, `dso510_scope_capture`, `dso510_scope_find_trigger`, `dso510_scope_print_csv` |
| GUI | `gui_init`, `gui_clear`, `gui_text`, `gui_printf`, `gui_fill_rect`, `gui_frame`, `gui_bar`, `gui_plot`, `gui_flush` |
| power | `power_off`, `system_reset`, `charger_present` |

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

## Entering IAP from the serial console

The vendor bootloader is the AT32 MSC-IAP demo.  It boots the application only
when the upgrade flag word at `0x08006800` equals `0x41544B38` (ASCII `ATK8`)
and no button is held; otherwise it stays in IAP.

`iap` reads that flag, erases the flag page if needed, drops the USB D+
pull-up (so the host sees a disconnect), and resets.  The bootloader then stays
in IAP and exposes the `Msc iap` USB volume without holding OK.  After you copy a valid `.bin`, the bootloader re-programs the flag
and boots the application.

```text
iapflag      -> IAP flag @0x08006800 = 0x41544B38
iap          -> clears the flag, resets, USB IAP volume appears
iap hold     -> fallback: reset and hold OK through reset
```

If you enter IAP with `iap` and then abort without flashing, the device stays
in IAP (the flag is clear) until a successful update, exactly like the
OK-held boot path.

## GUI / text

`src/dso510_gui.c` keeps a full 320x240 16-bit framebuffer in SRAM and renders
the classic 5x7 bitmap font at scale 1..4.  Drawing is clipped and cheap;
`gui_flush()` pushes the whole buffer to the XMC 8080 bus.

```c
gui_init();
gui_clear(0x0000);
gui_fill_rect(0, 0, 320, 24, 0x001F);
gui_text(6, 4, "DSO-510 RE", 0xFFFF, 0x001F, 2);
gui_printf(8, 40, 0xFFFF, 0x0000, 2, "flash: %06lX", id);
gui_plot(8, 140, 304, 96, samples, count, 0x07FF, 0x0000);
gui_flush();
```

The demo's on-screen page shows:

- uptime
- W25Q64 flash ID
- charger/USB state
- last key code
- DAC/DMA state
- scope rate, sample count, min/max and trigger index
- a live waveform preview of the last capture

`lcd` on the serial console re-initialises the panel and redraws this page.

## Scope over serial

The scope front end is free-running:

```text
PB0..PB7  external ADC data bus (input)
PB8       TMR4_CH3 sample clock output
PA0       EXINT0 trigger input (hardware trigger not used yet)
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
selftest             run clock/flash/keys/scope/DAC checks
```

Example capture output:

```text
# capture ok count=512 rate=100000Hz trigger=137
# scope count=512 rate=100000Hz min=12 max=245
index,value
0,127
1,128
...
```

Plot it from the host with `tools/scope_plot.py`:

```sh
python3 tools/scope_plot.py /dev/ttyUSB0
python3 tools/scope_plot.py /dev/ttyUSB0 --samples 1024 --rate 10000 --save cap.csv
```

## Demo / self-test

The demo image is the test harness for the library:

- `selftest` checks the clock tick, W25Q64 ID, charger input, key inputs,
  a 256-sample scope capture and the DAC/DMA state.
- `info` reports the current key, charger and DMA state.
- `lcd` re-initialises the panel and redraws the status page.
- `keys` prints the raw state of all nine keys.
- `flash`, `sine on|off`, `off`, `iap` exercise the remaining blocks.

## Power off

Press **K1** (the power button, PD2) once.  The firmware turns off the PWM
outputs, blanks the LCD, stops the DAC, and drives **PD3** low.  PD3 is the
power-hold / system-enable line: the stock `shutdown_or_poweroff()` at
`0x0801B806` clears it and then halts.

If the unit does not actually lose power, PD3 is not the latch on your board;
use the hardware power button long-press or disconnect the battery.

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
info        uptime, last key, charger, DMA state
flash       read W25Q64 JEDEC/MID
keys        raw state of keys 1..9
lcd         re-init LCD and redraw the status page
update      stage and program a new app image (used by tools/update.py)
sine on     start DAC sine
sine off    stop DAC sine
buzzer off  silence the buzzer
off         power off (PD3 low)
iap         clear the bootloader flag and reset into IAP
iap hold    reset and wait for OK-held (fallback)
iapflag     show the bootloader upgrade flag
```

`iap` clears the upgrade flag at `0x08006800` and resets, so the bootloader
enters the `Msc iap` volume without holding any key.  `iap hold` keeps the old
2-second hold-OK fallback.

Holding any key except K1 for 3 seconds also resets the MCU; hold OK through
that reset to land in IAP.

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

## DAC note

The firmware first tries the recovered DMA design (TMR6 update -> DMA2 channel
3 -> DAC1).  If the DMA transfer counter does not move, it disables TMR6 and
falls back to updating the DAC from the main loop (a slow sine), so you still
get an output on PA4.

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
