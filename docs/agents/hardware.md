# Hardware and memory facts

Back to [AGENTS.md](../../AGENTS.md).  Recovered map: `docs/notes/peripheral-layout.md`.

## Core

- MCU: AT32F403AVGT7, Cortex-M4F.
- Clock: HEXT 8 MHz /2 x 60 = 240 MHz; AHB 240; APB1/APB2 120.
- USB clock: HICK 48 MHz (`CRM_MISC3` bits 8/9), ACC trim 7980/8000/8020.
- RAM: `0x20000000`, 224 KiB; stack top `0x20038000`.
- App area: `0x08007000`; settings page `0x08006000`; vendor IAP flag
  `0x08006800` (`0x41544B38`).

## LCD

ST7789-class 320x240, 16-bit, XMC bank1:

- command `0x6001FFFE`, data `0x60020000`
- XMC `BK1CTRL1=0x5010`, `BK1TMG1=0x02020424`,
  `BK1TMGWR1=0x02020202`, `EXT1` low byte 0x08

## W25Q64 (8 MiB, SPI3)

- SCK PC10, MISO PC11, MOSI PC12, CS PD12.
- **IOMUX remap required:** `CRM_APB2EN` IOMUX clock + `IOMUX[0x28]`
  bits 24:25 = 3.  Without it the flash reads `0x000000`.
- After the bootloader used its virtual disk, issue W25Q reset
  0xAB (release power-down), 0x66 (enable reset), 0x99 (reset).

## External ADC (scope capture)

3PA1030 parallel data PB0-PB7, sample clock PB8 (TMR4_CH3), trigger PA0
(EXINT0).

## Analog front end / input divider

Range pins PC4, PE6, PE5, PE4 (bit3..bit0); coupling pin PC5.

- The range pins are high impedance, so they are driven by the pin *pull
  direction* (SCR/CLR while the pin is an input with pull-up/pull-down),
  exactly like the stock `FUN_08008834`.
- PC5 is different: the stock boot code configures it as a push-pull output,
  and an input pull is too weak to move the coupling switch.  It is owned by
  `src/dso510/scope.c` (low = AC, high = DC).
- Range code, high = pull-up:

  ```text
  code: 0    1    2    3    4    5    6    7    8    9
  bits: 1100 1000 1110 1001 1101 0000 0100 0010 0001 0101
  ```

- The default code after boot comes from the stock settings page
  (`*(uint32_t *)0x08006000 >> 16`, 0..9); the stock `Coupling: AC/DC` item is
  the saved byte at `0x08006001`.
- Measured with a probe on the CAL output (1 kHz square, 512 samples at
  100 kHz, counts p-p): code 1 ~173, 0 ~81, 6 ~84, 7 ~42, 2 ~35, 8 ~18,
  3 ~17, 4/9 ~9 - five ~2x attenuation steps in two banks.
- The firmware always starts in AC (PC5 low, the factory setting) and is biased
  at mid-scale (mean ~128-132), so **DC levels cannot be measured** in the
  default mode; calibrate amplitude (Vpp), not a DC offset.  `coupling dc`
  drives PC5 high as the stock app's other setting does.

## Keys

| Key | Pin | Name | Notes |
| --- | --- | --- | --- |
| K1 | PD2 | PWR | EXINT2, shuts down from the ISR; not a scan key |
| K2 | PC9 | RUN | |
| K3 | PC7 | UP | |
| K4 | PC8 | DOWN | |
| K5 | PC6 | MODE | with OK: page toggle chord |
| K6 | PD13 | AUTO | also the vendor IAP update key |
| K7 | PB15 | RIGHT | |
| K8 | PB14 | OK | with MODE: page toggle chord |
| K9 | PB13 | LEFT | |

- Scan codes 1..9, stock long-press codes 0x0A..0x0E.  K1/PD2 is EXINT2
  (IOMUX EXINTC1 bits 11:8 = 3, falling edge, NVIC IRQ 8) and shuts the board
  down from the interrupt, not through the key event queue; the others are
  normal scanned GPIOs.
- `PWR` (small black notch at the bottom left of the screen) and
  `RUN`/`UP`/`DOWN`/`MODE`/`AUTO` are front-panel buttons; `LEFT`, `RIGHT` and
  `OK` are the three-way wheel on the top edge (turn left, turn right, push).
  It is **not** an encoder - they are scanned as three ordinary GPIO keys, so a
  wheel move produces a normal press event.
- Printed names come from `key_name()` in `src/dso510/dso510.c` (used by the
  LCD, `info`, `keys`, `selftest` and the console key events).

## Battery

- **ADC1 channel 13 on PC3**, 12-bit, 3.3 V ref on VDDA, ADCDIV = 2 -> 20 MHz
  ADC clock.  One conversion, OSN1 = channel 13, ordinary group, software
  trigger; the stock `FUN_08009408` uses the same channel and the capacity
  table in `battery_percent()`.
- Stock scaling is `raw * 3.3 / 4095 * 2` (it doubles via
  `__aeabi_dadd(x, x)`), i.e. a 2:1 divider with a 3.3 V reference = 6.6 V full
  scale; on hardware that reads ~8 % high (a full pack is raw ~2770, stock
  calls it 4.47 V).  `BATTERY_FULLSCALE_MV` in `src/dso510/battery.h` is the
  measured pack voltage at raw == 4095 (6200 mV, from a full 1S Li-ion at
  4.20 V); refine it against a multimeter if needed.
- The stock monitor only samples while unplugged and forces 100 % while
  charging.  Connecting the charger lifts the pack terminal voltage by about
  0.1 V before any charge is added, so the service uses
  `battery_percent_charging()` while the sampled `charging` flag is set: the
  same table applied to `pack_mV - BATTERY_CHARGER_OFFSET_MV` (100 mV,
  measured).
- Charger/USB detect: PA8, **active low** (`GPIOA.IDT bit 8 == 0`), read by
  `battery_charging()`.  Measured: low while the charger IC is charging, high
  once the pack is full even with USB attached - it is a "charging" status, not
  raw VBUS presence.

## Buzzer

TMR11 CH1 (PB9), owned by `src/dso510/buzzer.c`.  Stock default is silent;
`buzzer_init()` sets `TMR11->C1DT = 0`, `buzzer_beep()` pulses it.

## Power hold

PD3 is driven low by `power_off()`; PWR/PD2 EXINT2 calls the same
`power_off_hw()` from the interrupt.  The EXINT line is released by
`power_key_arm()` only after the pin has been seen high for 20 ms.

## Bootloader facts (`firmware/dumps/bootloader.bin`)

- Base `0x08000000`; app base `0x08007000`; settings page `0x08006000`.
- IAP entry check at `0x080027F4`:

  ```c
  if ((GPIOD->idt & 0x6D72) == 0x6D72)
      jump_to_app(0x08007000);
  else
      stay in IAP;
  ```

  The update key is PD13 (K6/OK), included in mask `0x6D72`.
- The flag at `0x08006800` is only written after a successful update to mean
  "upgrade complete"; it is **not** read to decide boot vs IAP.
- Software attempts to drive PD13 low and jump to the bootloader failed: the
  bootloader's GPIO init drives PD13 high again, even with the config locked.
  Do not repeat those experiments.
- The IAP bootloader uses the W25Q64 as its virtual FAT disk, which is why the
  W25Q state must be reset when the app starts.
