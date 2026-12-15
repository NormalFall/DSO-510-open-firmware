# Firmware architecture, files, tasks

Back to [AGENTS.md](../../AGENTS.md).

## Source layout

```text
custom-fw/
  src/dso510/                  board/library layer (self-contained modules,
                               headers next to their sources)
    dso510.h                   public board API
    regs.h                     minimal AT32 register map
    dso510.c                   clocks, GPIO, UART, SPI3/W25Q, LCD, keys, power,
                               front end, internal flash, reset
    siggen.h/.c                signal generator: DAC1 on PA4, TMR6 + DMA2 C3,
                               the eight stock waveforms, DMA supervisor
    buzzer.h/.c                buzzer: TMR11 CH1 on PB9, silent at boot
    battery.h/.c               battery service: ADC1 ch13, pack mV, capacity
                               table + charger offset, PA8 charger detect
    cal.h/.c                   probe calibration state, applied by the capture
                               pipeline
    scope.c                    external ADC capture via TMR4 + DMA1 C7,
                               owns the AC/DC coupling pin PC5
    gui.h/.c                   320x240 framebuffer, text, rounded boxes,
                               bars, plot
    font.h                      gui_font_t face description
    font_spleen.c              Spleen 5x8 + 8x16 bitmaps (BSD-2, generated)
    update.h/.c                W25Q staging + CRC32 + RAM programmer
  src/page/                    pages + shared UI state
    dso510_rtos.h              RTOS task layout, ui_state_t, page APIs,
                               hold thresholds (KEY_HOLD_MS/KEY_LONG_MS)
    app_debug.c                console/scope/house/siggen/gui task bodies,
                               ui_state_t, status page, `.noinit` boot counter
    app_test.c                 test page: button coverage, probe calibration,
                               loop test, trigger test, progress page
  src/input/                   key input service (app layer, not board layer)
    input.h/.c                 10 ms scan, debounce, press timestamps,
                               PRESS/RELEASE/CHORD event queue
  include/                     kernel/USB configuration headers
    FreeRTOSConfig.h           kernel configuration (240 MHz, 1 kHz, 16 KiB heap)
    usb_serial.h               USB CDC console API
  src/                         entry point, kernel glue, console transport
    rtos_time.c                SysTick/tick hand-over, millis, delay_ms, hooks
    usb_serial.c               USB CDC-ACM console (AT32 USB stack)
    main.c                     bring-up, task creation, console commands
    startup.c                  vector table (SVC/PendSV/SysTick + USB IRQ 20)
    reset.S                    SP, data/bss/ramfunc copy, FPU, VTOR
  third_party/at32usb/         vendor USB device/CDC stack + CMSIS
  third_party/freertos/        FreeRTOS-Kernel 11.1.0 (MIT)
  tools/update.py              host updater
  tools/test_battery.py        hardware test: flash + verify the battery path
  tools/watch_iap.sh           wait for Msc iap volume
  tools/scope_plot.py          CSV scope plotter
  tools/screenshot.py          `shot` -> PNG (framebuffer over USB CDC)
```

## Tasks

Defined in `src/page/dso510_rtos.h` (keep stacks and `configTOTAL_HEAP_SIZE`
in sync):

```text
console  prio 4  3 KiB    USB/USART console, updater loop (only console writer)
scope    prio 3  2 KiB    owns TMR4 + DMA1 C7, queue-driven captures
input    prio 2  1 KiB    10 ms key scan -> PRESS/RELEASE/CHORD queue
house    prio 2  1.25 KiB 1 s battery sample (ADC1)
siggen   prio 2  1 KiB    supervises DAC1/TMR6/DMA2 C3, software fallback
gui      prio 1  2 KiB    framebuffer redraw on notify or 1 s timeout
IDLE     prio 0  0.75 KiB wfi
```

## Linker / startup

- App link base `0x08007000`; vector table at the start.
- `.ramfunc` is linked in RAM and copied from flash by `reset.S`; symbols
  `_sramfunc`/`_eramfunc` (`make report` prints the range).  It holds
  `ram_program_app`.
- BSS starts after `.ramfunc`.  It is dominated by the 320x240x2 framebuffer
  (~150 KiB) plus the 16 KiB FreeRTOS heap and the task/queue state; run
  `make report` for the current total and the remaining RAM.
- `.noinit` holds the boot counter shown in the LCD header as `boot N` (owned
  by `src/page/app_debug.c`).
