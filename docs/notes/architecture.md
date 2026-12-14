# DSO-510 firmware architecture

This note captures the recovered application structure. Addresses are **runtime flash
addresses**; subtract `0x08007000` to get file offsets.

## RTOS

The firmware uses **FreeRTOS**:

- `IDLE` task name at `0x0804a804`
- `Tmr Svc` timer-service task name at `0x08024660`
- Recovered kernel functions:
  - `xQueueCreate` — `0x0802fb0c`
  - `xQueueGenericSend` — `0x0802fc1c`
  - `xQueueReceive` — `0x08030180`
  - `xTaskCreate` — `0x08030e04`
  - `xTimerCreate` — `0x080316a8`
  - `pvPortMalloc` — `0x0802cfe4`
  - `vPortFree` — `0x0802f990`

The tick rate is 1 kHz: `Timer1` has period 10 and acts as a 10 ms housekeeping callback;
`Timer2` has period 1000 and acts as a 1 s callback.

## Tasks

Recovered from the four `xTaskCreate` calls in `main`:

| Task | Entry | Priority | Stack | Name string | Handle |
| --- | --- | --- | --- | --- | --- |
| `display` | `0x0802db54` | 2 | 512 words (2 KiB) | `0x0802b658` (`"display"`) | `0x20001ee4` |
| `key` | `0x0802dc28` | 4 | 128 words (512 B) | `0x0804b5be` (`"key"`) | `0x20001ee8` |
| `osc` | `0x0802dce0` | 1 | 320 words (1.25 KiB) | `0x0804ab11` (`"osc"`) | `0x20001eec` |
| `IDLE` | FreeRTOS internal (`0x0802c0c8` in this image) | 0 | 64 words (256 B) | `0x0804a804` | — |

`Tmr Svc` is created internally by FreeRTOS when the scheduler starts.

`main` itself is at `0x080290f8` (large, ~9.5 KiB). It sets `SCB->VTOR = 0x08007000` early,
configures clocks/peripherals, creates the RTOS objects, and starts the scheduler.

## Queues / semaphores / timers

Created in `main`:

| Object | Create call | Length / period | Item size | RAM handle |
| --- | --- | --- | --- | --- |
| display event queue | `xQueueCreate(30, 0)` | 30 | 0 | `0x20001ecc` |
| key event queue | `xQueueCreate(15, 1)` | 15 | 1 | `0x20001ed0` |
| display mutex/semaphore | `xQueueCreate(1, 0)` | 1 | 0 | `0x20001ed4` |
| auxiliary semaphore | `xQueueCreate(1, 0)` | 1 | 0 | `0x20001ed8` |
| `Timer1` | `xTimerCreate("Timer1", 10, cb=0x0802ef00)` | 10 ticks (10 ms) | — | `0x20001edc` |
| `Timer2` | `xTimerCreate("Timer2", 1000, cb=0x0802f16c)` | 1000 ticks (1 s) | — | `0x20001ee0` |

`queue_display_events` carries a 1-byte message ID in the range 0..29. `queue_key_events`
carries a 1-byte key code in the range 1..14.

## `display` task

`task_display` at `0x0802db54`:

1. Receives a message ID from `queue_display_events` (`xQueueReceive`, 1-byte item).
2. Takes/gives the display mutex at `0x20001ed4`.
3. Dispatches through a **30-entry function-pointer table at `0x08034bd0`**:

```text
display_handler_table[0]  0x0800b6dc
display_handler_table[1]  0x0800b841
display_handler_table[2]  0x0800bc8d
display_handler_table[3]  0x0800c07d
display_handler_table[4]  0x0800c931
display_handler_table[5]  0x0800cfa5
display_handler_table[6]  0x0800d1b1
display_handler_table[7]  0x0800d2d9
display_handler_table[8]  0x0800d5d9
display_handler_table[9]  0x0800d699
display_handler_table[10] 0x0800b895
display_handler_table[11] 0x0800b95d
display_handler_table[12] 0x0800b9b9
display_handler_table[13] 0x0800baf1
display_handler_table[14] 0x0800bb35
display_handler_table[15] 0x0800bb79
display_handler_table[16] 0x0800bbd5
display_handler_table[17] 0x0800bc31
display_handler_table[18] 0x0800da91  (no-op/default)
display_handler_table[19] 0x0800da91
display_handler_table[20] 0x0800da91
display_handler_table[21] 0x0800bd15
display_handler_table[22] 0x0800bd71
display_handler_table[23] 0x0800be45
display_handler_table[24] 0x0800bf2d
display_handler_table[25] 0x0800bf95
display_handler_table[26] 0x0800da91
display_handler_table[27] 0x0800da91
display_handler_table[28] 0x0800da91
display_handler_table[29] 0x0800da91
```

(The table stores Thumb pointers; the values above are the even entry addresses.)

## `key` task

`task_key` at `0x0802dc28` waits on `queue_key_events` and dispatches key codes 1..14
through a 14-entry table at **`0x0802dca8`**:

| Key | Handler | Key | Handler |
| --- | --- | --- | --- |
| 1 | `0x0800acdc` | 8 | `0x08009984` |
| 2 | `0x0800af00` | 9 | `0x0800a688` |
| 3 | `0x0800b0f8` | 10 | `0x0800ab64` |
| 4 | `0x08009fc0` | 11 | `0x0800ab68` |
| 5 | `0x0800aba0` | 12 | `0x0800aadc` |
| 6 | `0x08009788` | 13 | `0x0800a8f4` |
| 7 | `0x0800ace4` | 14 | `0x0800aa48` |

The task also writes `TMR11_CCR4` (`0x40015434`) from `DAT_200003b6` when that value is
non-zero, which is most likely a beeper/backlight PWM duty. `Timer1` clears that value
after a short delay.

## `Timer1` (10 ms): key scan and housekeeping

`timer1_cb_10ms` at `0x0802ef00`:

- Scans GPIOB/C/D input bits. The scan tables are:
  - key codes: `0x080349e4`
  - GPIO port bases: `0x080349f8` (`GPIOD`, `GPIOC`, `GPIOB`, ...)
  - bit masks: `0x08034a1c`
- Debounces each key over multiple ticks and sends the resulting key code to
  `queue_key_events` with `xQueueGenericSend`.
- Reads `TIM2_CNT` (`0x40000024`) and computes a frequency (`1e9 / (2 * count)`), most
  likely the external frequency-counter / signal-generator readback.
- Maintains 1-second counters, UI timeouts, auto-shutdown countdown and battery/charge
  state.

## `Timer2` (1 s): power / auto-shutdown / battery

`timer2_cb_1s` at `0x0802f16c`:

- Handles auto-shutdown timing. It uses thresholds 900/1800/3600 ticks for the three
  modes in `DAT_200003b9`.
- On threshold it calls `shutdown_or_poweroff(0x55)` at `0x0801b218`, a long routine that
  configures USB endpoints, writes a 0x200-byte settings packet, drives `GPIOD` and
  `TMR9_CCR4`, and enters an infinite loop. This is almost certainly the controlled
  power-off path.
- The sibling function `0x0802f1cc` (`usb_ep_config`) manipulates `USBFS` endpoint
  registers at `0x40005C00 + ep*4`.

`battery/power monitor` at `0x08009408` (called from the 1 s path):

- Reads `GPIOA_IDR` (`0x40010808`) bit 8 — likely a charger/USB-presence input.
- Configures and reads ADC1 (`0x40012400`), does float math and threshold comparisons.
- Sends display message ID 10 (`0x0800b894` handler) under low-battery conditions.
- This matches the `Battery low, charge now` string.

## `osc` task

`task_osc` at `0x0802dce0` is the acquisition/trigger/measurement engine. It:

- Takes the display mutex (`0x20001ed4`) and checks the current mode `DAT_200003bc`.
- Programs/uses **DMA1 Channel 7** (`0x40020080`), **DMA2 Channel 1** (`0x40020408`) and
  **DMA2 Channel 2** (`0x4002041C`) for sample movement.
- Uses **TMR12** (`0x40001800`), **TMR9** (`0x40014C00`), **TMR8** (`0x40013400`) and
  **ADC1/2/3** (`0x40012400`/`0x40012800`/`0x40013C00`).
- Sends display updates through `queue_display_events` (message IDs seen include 2, 4, 10).
- Calls acquisition/trigger helpers around `0x08015d08`, `0x08018310`, `0x08018678`,
  `0x0801ad00`, `0x0801a95c`, etc.
- Runs the trigger.  In trigger mode (`0x200000ec == 2`) it either scans the DMA
  buffer in software for the level crossing and retimes TMR12 (timebases >= 4) or
  relies on the `EXINT0`/TMR12 hardware path (< 4).  The settings map, the
  decompiled handler and the fact that `EXINT0` is never armed are in
  [`trigger.md`](trigger.md).

## Active IRQs (AT32F403A names)

The vector table has 81 IRQ entries, but only these are non-default:

| IRQ | AT32F403A name | Handler | File offset |
| --- | --- | --- | --- |
| 6 | `EXINT0` | `0x08009360` | `0x02360` |
| 12 | `DMA1_Channel2` | `0x08008f70` | `0x01f70` |
| 15 | `DMA1_Channel5` | `0x080091d0` | `0x021d0` |
| 17 | `DMA1_Channel7` | `0x08009204` | `0x02204` |
| 20 | `USBFS_L_CAN1_RX0` | `0x0801c8b0` | `0x158b0` |
| 29 | `TMR3_GLOBAL` | `0x0801c728` | `0x15728` |
| 43 | `TMR8_BRK_TMR12` | `0x0801c84c` | `0x1584c` |
| 44 | `TMR8_OVF_TMR13` | `0x0801c888` | `0x15888` |

The USB path is real: `USBFS` base is `0x40005C00`, and the USB IRQ handler is large
(2566 bytes), consistent with a USB MSC/oscilloscope data interface.

## Peripheral bases relevant to this image

From Artery's AT32F403A/407 header (vendored under `vendor/at32f403a/`):

| Peripheral | Base |
| --- | --- |
| `TMR2` | `0x40000000` |
| `TMR3` | `0x40000400` |
| `TMR4` | `0x40000800` |
| `TMR5` | `0x40000C00` |
| `TMR6` | `0x40001000` |
| `TMR7` | `0x40001400` |
| `TMR12` | `0x40001800` |
| `TMR13` | `0x40001C00` |
| `TMR14` | `0x40002000` |
| `USBFS` | `0x40005C00` |
| `EXINT` | `0x40010400` |
| `GPIOA` | `0x40010800` |
| `GPIOB` | `0x40010C00` |
| `GPIOC` | `0x40011000` |
| `GPIOD` | `0x40011400` |
| `GPIOE` | `0x40011800` |
| `ADC1` | `0x40012400` |
| `ADC2` | `0x40012800` |
| `TMR1` | `0x40012C00` |
| `SPI1` | `0x40013000` |
| `TMR8` | `0x40013400` |
| `USART1` | `0x40013800` |
| `ADC3` | `0x40013C00` |
| `TMR9` | `0x40014C00` |
| `TMR10` | `0x40015000` |
| `TMR11` | `0x40015400` |
| `I2C3` | `0x40015C00` |
| `DMA1` | `0x40020000` |
| `DMA2` | `0x40020400` |
| `CRM` | `0x40021000` |
| `FLASH` | `0x40022000` |
| `CRC` | `0x40023000` |
| `XMC` | `0xA0000000` |

## Recovered peripheral map (2025 round)

The detailed map is in [`peripheral-layout.md`](peripheral-layout.md).  Key points that
extend the sections above:

- **Clock tree**: HEXT 8 MHz / 2 x 60 = 240 MHz SCLK, AHB 240, APB1/APB2 120 MHz.
- **External ADC**: samples arrive on PB0-PB7; PB8 is the `TMR4_CH3` sample clock, PA0 is
  `EXINT0` trigger.  DMA1 C3/C5/C7 and DMA2 C1/C2 read `GPIOB.IDT` into the 30100-byte
  buffer at `0x20000280`.  TMR3/TMR4/TMR5/TMR8 provide the interleaved timing and TMR12
  places the trigger point.
- **Signal generator**: TMR6 update triggers DAC1 (PA4) through DMA2 C3; the wave table
  is 100 halfwords at `0x200002EA`.
- **SPI3 / W25Q64**: PC10/11/12 + PD12 CS; the app implements `0x03/0x02/0x20/0x05/0x90`.
- **LCD**: ST7789-class 320x240 16 bpp through XMC bank1; command `0x6001FFFE`, data
  `0x60020000` (RS = A17).  XMC timing is recovered exactly.
- **Keys**: nine inputs, short codes 1..9 and long codes 0x0A..0x0E.
- **Custom firmware**: `custom-fw/` is a buildable image that exercises all of the above.

## Next useful steps

1. Map the 30 display message IDs to actual screens/dialogs by xrefs to UI strings and
   by tracing `xQueueGenericSend(queue_display_events, ...)` call sites.
2. Map key handlers 1..14 to named menu actions (physical pins are now known).
3. Reverse the FPGA register protocol at `0x60000000` and the exact ADC sample-rate
   interleaving (the MCU-side DMA/timer setup is recovered).
4. Reverse the USB MSC protocol (`USBFS` IRQ handler, `usb_ep_config`,
   `shutdown_or_poweroff`) and the `AT32 Disk0` response.
5. Use the vendored `AT32F403Axx_v2.svd` to annotate the remaining peripheral registers
   in Ghidra.
6. Verify `custom-fw/` on hardware and, if needed, recover the XMC pin mux from the
   bootloader.
