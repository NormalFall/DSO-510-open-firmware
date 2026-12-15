# RTOS invariants

Back to [AGENTS.md](../../AGENTS.md).

## SysTick and kernel vectors

- The scheduler is the only owner of SysTick after `vTaskStartScheduler()`.
  `SysTick_Handler()` lives in `src/rtos_time.c`, increments `millis()` and
  forwards to `xPortSysTickHandler()` only while the scheduler runs.  Do not
  add a second SysTick handler or reprogram `SYST_RVR` from task context.
- `systick_init()` must stay in the bring-up path: `delay_ms()` is used by
  USB/LCD bring-up before the scheduler exists, and without it those delays
  become no-ops.
- `systick_init()` must also reset the **inherited** interrupt state: clear the
  SysTick priority byte in `SHPR3` (`0xE000ED20`, bits 31:24) to 0 and clear
  `BASEPRI`.  The updater jumps into `reset.S` without a chip reset, so the new
  image inherits SysTick at priority `0xFF` (set by `xPortStartScheduler()`) and
  a `BASEPRI` raised by the first pre-scheduler critical section
  (`xSemaphoreCreateMutex()` in `battery_init()`) that nothing lowers again
  because `uxCriticalNesting` starts at `0xaaaaaaaa`.  A cold boot masks
  nothing (SysTick's priority is still 0); on a warm start the tick stops and
  `delay_ms()` spins forever on a frozen `millis()`.
- Kernel-owned exceptions use the names from `include/FreeRTOSConfig.h`
  (`vPortSVCHandler` -> `SVC_Handler`, `xPortPendSVHandler` ->
  `PendSV_Handler`).  `src/startup.c` must keep vector slots 11
  (`SVC_Handler`), 14 (`PendSV_Handler`) and 15 (`SysTick_Handler`);
  `xPortStartScheduler()` asserts the first two at boot.
- USB IRQ 20 is NVIC priority 6 (below
  `configMAX_SYSCALL_INTERRUPT_PRIORITY` = 5) and must not call FreeRTOS APIs -
  it only fills the CDC rings.
- `configASSERT`, the stack-overflow hook and the malloc-failed hook all halt
  the CPU after printing; they are the RTOS equivalent of a hard fault.

## Output: only the console task writes

Only the `console` task writes to the consoles (UART or USB CDC).  Other tasks
post events (`input_event_t`) or shared state, which keeps command output from
interleaving.  One deliberate exception: the one-shot `DMA2 C3 : running` /
`... falling back ...` line the `siggen` task prints when its DMA verdict
changes.  It is CR/LF wrapped and ends with a `> ` prompt.

## Peripheral ownership

| Owner | Owns | Rule |
| --- | --- | --- |
| `scope` task | TMR4, DMA1 C7, `dso510_scope_capture()`, AC/DC coupling (PC5) | call `app_scope_capture()`, never `dso510_scope_capture()`, from another task; `dso510_scope_set_coupling()` is the only PC5 driver.  The task also captures on its own for the status-page preview (`app_scope_live_set()`, 15 Hz by default, `scope live` on the console) while that page is visible; an explicit capture request pauses the preview for 2 s so the caller can print what it captured |
| `siggen` task | DAC1, TMR6, DMA2 C3 | configure via `siggen_set_wave/frequency/amplitude/duty()` (own mutex, never the ui lock); `siggen_debug_dump()`/`siggen_rate_test()` print, so only the console calls them |
| `house` task | ADC1 (battery on PC3), PA8 charger detect | only `battery_poll(millis())`; others read `battery_snapshot()`/`battery_voltage_mv()`/`battery_percent_estimate()`/`battery_charging()` |
| `input` task | key pins | see [input](input.md) |

- The `siggen` task makes the generator usable: `siggen_poll(millis())` every
  20 ms verifies DMA2 C3 is really moving samples, falls back to stepping the
  DAC from software when it is not, and publishes `ui_state_t.dma_ok`.  It
  starts nothing - the output stays off until a command or the test page
  enables it - and it returns `SIGGEN_DMA_OFF` (not `SIGGEN_DMA_UNKNOWN`) while
  stopped, so `-1` keeps its "still deciding" meaning.
- `siggen.c` owns the generator hardware only; the loop-test checklist belongs
  to `ui_state_t.test`, not to that module.
- **ADC1 state survives an in-app update** (the jump does not reset
  peripherals), so `battery_init()` must clear `CTRL1`/`CTRL2`/`STS` and let
  the converter settle before reconfiguring and calibrating, and returns
  non-zero if calibration or the priming conversion fails.  Re-flashing over an
  image that was sampling corrupts the calibration without it.

## Locking and stack budget

- `ui_state_t` is shared through `app_ui_lock()`/`app_ui_unlock()`; never read
  or write it without the mutex, including the test-page state
  (`ui_state_t.test`) and the `screen` selector.
- Lock order is **ui -> cal** and **ui -> battery**.  Neither the calibration
  module nor the battery module takes the ui lock, so the gui may snapshot
  while drawing.  The calibration mutex is never held across a conversion, a
  capture or console output.
- Anything that copies `scope_view_t` (~2 KiB) must use a static: the console
  task stack is 3 KiB (`cmd_scope`/`selftest` share one file-static view).
- Never run a capture while holding the ui mutex (the GUI would freeze).
- Keep `configTOTAL_HEAP_SIZE` and the task stacks in sync; `info` prints free
  and min-ever heap, `tasks` prints the stack high-water marks.  Check them
  before shrinking anything.

## Update path

- The updater runs inside the `console` task (busy loop while
  `dso510_update_active()`).  `ram_program_app` executes with interrupts masked
  (`cpsid i`) and never returns, so no kernel code may run while internal flash
  is being programmed.
- **Stack pointer hand-over is critical.**  A task runs in thread mode on PSP,
  so the updater's hand-over must clear `CONTROL.SPSEL` before jumping
  (`ram_program_app`) and `Reset_Handler` must do the same before it touches a
  stack (`src/reset.S`); otherwise the new image runs its bring-up on the old
  task stack, inside its own `.bss`/heap, and hangs as soon as it creates
  tasks.  Keep both halves - the `reset.S` half also protects images flashed
  by an older updater.
- `shot` holds the ui mutex for the whole 153600-byte dump (that keeps the
  framebuffer consistent) and writes with `usb_serial_putc()` only - never
  `uart_putc()`, which would block on USART1 for 13 s at 115200.
