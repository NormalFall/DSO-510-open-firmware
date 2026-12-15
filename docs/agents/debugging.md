# Debugging notes and gotchas

Back to [AGENTS.md](../../AGENTS.md).

## SPI flash and reset

- If `flash` returns `0x000000`, check: (1) `CRM_APB2EN` IOMUX clock enabled;
  (2) `IOMUX[0x28]` bits 24:25 = 3; (3) W25Q reset sequence 0xAB/0x66/0x99.
- Do not use `locktest` to drive PD13 low for IAP; the bootloader's pull-up
  write overrides it.
- `system_reset()` / `NVIC_SystemReset()` is the official CMSIS path, but a
  soft reset after full app init did not reliably re-enumerate USB in testing.
  Prefer the updater's jump-to-new-app path or physical OK+Power.
- The updater's RAM programmer verifies each word after writing; on failure it
  loops.  Recover via physical IAP.

## Console transport

- `uart_puts` adds `\r` before `\n`; strings that already contain `\r\n`
  produce `\r\r\n`.  Harmless, but avoid double CR in new code.
- The USB CDC TX/RX rings are in `usb_serial.c`; `usb_serial_poll()` must be
  called from the console task (it is, once per tick).  The updater drains USB
  RX directly with `usb_serial_getc()`.
- A host that closes the port does **not** deconfigure the CDC device: the bulk
  IN endpoint just stops completing and the TX ring stays full.  Do not let
  `usb_serial_putc()` wait for it - it gives the host `USB_TX_STALL_MS` (1 s)
  and then drops output, because a blocked console task stops consuming key
  events while the GUI keeps redrawing (the buttons look dead).  The USB page
  reserves a whole frame with `usb_serial_tx_space()` and drops frames instead;
  `app_usb_poll()` leaves with `reason=host stalled` after 2 s of that.
- Known pre-existing quirk (also present in the bare-metal build - do not chase
  it as an RTOS regression): a command typed in the first second after boot can
  arrive with junk bytes (e.g. `unknown command: ============info`).  The
  vendor CDC stack reports phantom RX data while the boot banner is still being
  transmitted (`cdc_class.c` PMA buffer).  It is cosmetic: `tools/update.py`
  drains the banner and waits for `>` first, so updates are unaffected.
- A CDC bulk transfer whose last packet is exactly 64 bytes must be terminated
  with a zero-length packet, or the host keeps waiting for the end of the
  transfer until the next one starts.  `usb_serial_poll()` sends the ZLP
  (`tx_need_zlp`).  Symptom when it is missing: a reply only appears after the
  next keystroke, for every reply that happens to be a multiple of 64 bytes.

## DMA request routing

Easy to get wrong - the two instances differ:

- `DMA1` channel 7 (scope) **needs** flexible mode:
  `DMA_SRC_SEL1(DMA1) |= 1<<24` and `CH7_SRC = 0x4F` (TMR4 overflow),
  programmed per capture in `dso510_scope.c`.
- `DMA2` channel 3 (DAC1) must have flexible mode **off**: DAC1 is hard-wired
  to DMA2 C3.  Turning on `DMA_SRC_SEL1(DMA2)` bit 24 reroutes the channel to
  the mux and DAC requests are never seen - a sweep of all 256 request ids
  moves nothing, flex-off moves the counter for every trigger select.
  `dacdbg` prints the live `sel0/sel1/c3ctrl/dtcnt` if this regresses.
- Both timers also need their `IDEN` overflow-DMA bit (`TMR_IDEN_OVFDEN`,
  bit 8), otherwise the timer never requests anything.

## Generator diagnostics

`dacdbg` / `dacrate` are intentional diagnostics in `src/dso510/siggen.c`
(`siggen_debug_dump()` / `siggen_rate_test()`): they re-arm the generator, dump
the TMR6/DAC/DMA2 registers and time a one-shot 64K transfer to report the
request rate (expect ~100 kHz).  They print, so only the console calls them.

## RTOS symptom guide

| Symptom | Cause / fix |
| --- | --- |
| `RTOS ASSERT <file>:<line>` right after the banner | vector slots 11/14 wrong, or `configASSERT` caught a bad handler installation |
| `RTOS STACK OVERFLOW in '<task>'` | raise that task's stack in `src/page/dso510_rtos.h` (and/or `configTOTAL_HEAP_SIZE`) |
| `RTOS MALLOC FAILED` | increase `configTOTAL_HEAP_SIZE` |
| console alive, LCD never redraws | `gui` blocked on the `ui_state_t` mutex - look for code holding `app_ui_lock()` across a blocking call |
| `info` reports very low `heap: N free` | shrink stacks before adding features |
| buttons look dead, LCD keeps updating, no `KEY ...` lines | console task stuck writing to a closed USB host; check `usb_serial_putc()` never waits on a full TX ring (pre-fix symptom: 100 ms per byte) |
| USB page stays on screen after the PC GUI closes | host-lost is detected from the TX ring filling (`host stalled`), not from the CDC configured state |
| no USB descriptor after an in-app update | `CONTROL.SPSEL` hand-over or the `SHPR3`/`BASEPRI` reset (see [rtos](rtos.md)) |

## Build

`-MMD -MP` header dependencies are enabled, so a header change (especially
`FreeRTOSConfig.h`) rebuilds everything that includes it.  This matters: a stale
`port.o` built with a different config produces a silently broken image.
