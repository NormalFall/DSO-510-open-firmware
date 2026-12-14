# DSO-510 peripheral layout (recovered from `APP_DSO-510_V2.0.5`)

This is the peripheral map recovered from the application image at its real link
address (`0x08007000`).  Addresses are runtime addresses; subtract `0x08007000`
for file offsets.  The bootloader at `0x08000000..0x08006FFF` is **not** part of
the analysed image.

Hardware references (community teardown, partly unverified):

| Item | Part |
| --- | --- |
| MCU | Artery **AT32F403AVGT7** (Cortex-M4F) |
| External ADC | **3PA1030** (parallel output; captured through GPIOB) |
| SPI flash | **W25Q64** (8 MiB, SPI3 + PD12 chip select) |
| LCD | 2.8" 320x240, 16 bpp, ST7789-class 8080 bus through XMC |
| FPGA / glue | Anlogic-class small FPGA between ADC, LCD and MCU (reported) |

The firmware itself is the strongest evidence for the MCU side of this map.

## 1. Memory / boot layout

| Region | Address | Notes |
| --- | --- | --- |
| Bootloader | `0x08000000` | not in this image; initial SP is read from here |
| Settings page | `0x08006000` | 2 KiB, magic `0x55`/`0xAA` at byte 0 |
| Application | `0x08007000` | vector table at file offset 0, VTOR set here by `main` |
| Application end | `0x0804C480` | image size `0x45480` |
| SRAM | `0x20000000` | initial SP `0x200375D0` (≈224 KiB) |

The application vector table has **97 entries** (16 system + 81 IRQ).  The
default IRQ handler is `0x08007324` (`b .`).  Non-default IRQs:

| IRQ | Name | Handler | Purpose |
| --- | --- | --- | --- |
| 6 | `EXINT0` | `0x08009360` | external trigger from ADC/FPGA on PA0 |
| 12 | `DMA1_Channel2` | `0x08008F70` | LCD pixel DMA to XMC |
| 15 | `DMA1_Channel5` | `0x080091D0` | scope sample DMA |
| 17 | `DMA1_Channel7` | `0x08009204` | scope sample DMA |
| 20 | `USBFS_L_CAN1_RX0` | `0x0801C8B0` | USB mass-storage / IAP |
| 29 | `TMR3_GLOBAL` | `0x0801C728` | scope sampling timer |
| 43 | `TMR8_BRK_TMR12` | `0x0801C84C` | sampling / trigger timer |
| 44 | `TMR8_OVF_TMR13` | `0x0801C888` | sampling / trigger timer |

## 2. Clock tree

Recovered from the inlined clock init at the start of `main` (`0x080290F8`) and
`get_timer_clock_hz` (`0x08020118`):

| Clock | Value | Source |
| --- | --- | --- |
| HEXT | 8 MHz | external crystal |
| PLL input | HEXT / 2 = 4 MHz | `CFG.PLLHEXTDIV = 1` |
| PLL multiplier | 60 (encoded 59) | `CFG.PLLMULT = 0x3B` |
| SCLK | **240 MHz** | PLL, `CFG.PLLRANGE = 1` |
| HCLK / AHB | **240 MHz** | `AHBDIV = 1` |
| APB1 | **120 MHz** | `APB1DIV = 2` |
| APB2 | **120 MHz** | `APB2DIV = 2` |
| Timer clocks | 240 MHz | APB1/APB2 timer doubling |
| USB clock | 48 MHz HICK | `MISC3.HICK_TO_USB` (inherited/set by boot) |

The original firmware's `main` switches to HSI, resets the PLL/HEXT bits,
enables HEXT, programs the PLL, sets the dividers, and switches SCLK to PLL
using auto-step mode, matching Artery's `system_clock_config()` 240 MHz example.

## 3. GPIO layout

The table combines every `gpio_init()` call with the pin usage recovered from
the drivers.  `AF` is the AT32 "mux" mode.  Pin numbers are the physical port
bits.

| Port pin | Mode | Pull | Function | Evidence |
| --- | --- | --- | --- | --- |
| PA0 | input | none | `EXINT0` external trigger input | `GPIO_Init` @ `0x802A62E`, EXINT0 handler |
| PA1 | analog | — | ADC input / spare analog | `GPIO_Init` @ `0x802A7AE` |
| PA2 | AF | none | `TMR9_CH1` PWM | `FUN_08019F38` |
| PA3 | AF | none | `TMR9_CH2` PWM | `FUN_08019F38` |
| PA4 | analog | — | **DAC1 output** (signal generator) | `FUN_0801B8DC` @ `0x801B948` |
| PA5 | analog | — | DAC2 / analog input | `GPIO_Init` @ `0x800AFAE`, `0x802A71A` |
| PA7 | AF | none | `TMR14_CH1` PWM | `FUN_08019F38` |
| PA8 | input | up | charger / USB presence detect | battery monitor `0x08009408` |
| PA9 | AF | none | **USART1 TX** (debug console) | `main` @ `0x8029420` |
| PA10 | input | up | **USART1 RX** (console; not configured by stock app) | custom firmware / inferred |
| PB0–PB7 | input | none | **external ADC data bus** (8-bit) | `main` @ `0x802A6E4`, DMA reads `GPIOB.IDT` |
| PB8 | AF | none | `TMR4_CH3` **ADC sample clock output** | `main` @ `0x802A6CE` |
| PB9 | AF | none | `TMR11_CH1` PWM | `FUN_08019F38` |
| PB13 | input | up | key K9 | key scan table |
| PB14 | input | up | key K8 | key scan table |
| PB15 | input | up | key K7 | key scan table |
| PC4 | output | up | input divider range bit3 (`frontend`) | `main` @ `0x802A56C` |
| PC3 | analog | — | analog input (ADC?) | `main` @ `0x802A7A2` |
| PC5 | output | up | **input coupling** (low = AC, high = DC; stock `Coupling: AC/DC`) | `main` @ `0x802A5BE` |
| PC6 | input | up | key K5 | key scan table |
| PC7 | input | up | key K3 | key scan table |
| PC8 | input | up | key K4 | key scan table |
| PC9 | input | up | key K2 | key scan table |
| PC10 | AF | up | **SPI3 SCK** (W25Q64) | `FUN_08024C34` |
| PC11 | AF | up | **SPI3 MISO** | `FUN_08024C34` |
| PC12 | AF | up | **SPI3 MOSI** | `FUN_08024C34` |
| PD2 | input | up | key K1 | key scan table |
| PD3 | output | up | power-hold / system enable, high at boot, low at shutdown | `main` @ `0x80294C4`, `0x0801B806` |
| PD0, PD1, PD8, PD9, PD10, PD14, PD15 | AF | none | XMC 16-bit data/control | `main` @ `0x802952E` (mask `0xC703`) |
| PD4, PD5, PD7, PD11 | AF | none | XMC control (`NOE/NWE/NE1/A16`) | `main` @ `0x8029574` (mask `0x08B0`) |
| PD6 | output | none | LCD/FPGA reset pulse | `main` @ `0x80295C8/961E/9672` |
| PD12 | output | up | **W25Q64 chip select** (active low) | `FUN_08024C34` |
| PD13 | input | up | key K6 | key scan table |
| PE7–PE15 | AF | none | XMC 16-bit data/control | `main` @ `0x802954A` (mask `0xFF80`) |
| PE4, PE5, PE6 | output | up | input divider range bits 0..2 (configured after LCD init) | `main` @ `0x802A57C/588/594` |

The application **does** configure the XMC pins, through `gpio_init()` calls in
`main` at `0x802952E`, `0x802954A` and `0x8029574`.  Missing this mux is what
causes the cold-boot white screen; the custom firmware now configures it and
has been verified on hardware.  This is easy to miss: the
three calls use ARM `strd` to build the `gpio_init_type` on the stack, so a
simple `str`-only struct recovery sees the wrong pin masks.  The custom
firmware must configure these pins itself; the bootloader does not leave the
XMC mux in place on a normal boot.

### Keys

`timer1_cb_10ms` (`0x0802EF00`) scans nine keys and produces short/long codes.
Physically they are eight front-panel buttons plus a three-way wheel on the top
edge of the case (turn left, turn right, push):

```text
        top edge:   LEFT < ( OK ) > RIGHT

        front:      +----------------+  AUTO
                    |                |  MODE
                    |    screen      |  UP
                    |                |  DOWN
                    +----------------+  RUN
        PWR  <- bottom left of the screen (small black notch)
```

| Physical input | Label | Location | Port pin | Short code | Long code |
| --- | --- | --- | --- | --- | --- |
| K1 | PWR | front panel, bottom left of the screen (the small black notch) | PD2 | 1 | 0x0A |
| K2 | RUN | front panel, bottom of the right column | PC9 | 2 | 0x0B |
| K3 | UP | front panel, arrow up | PC7 | 3 | — |
| K4 | DOWN | front panel, arrow down | PC8 | 4 | — |
| K5 | MODE | front panel, middle of the right column | PC6 | 5 | 0x0C |
| K6 | AUTO | front panel, top of the right column | PD13 | 6 | 0x0D |
| K7 | RIGHT | top wheel, turn right | PB15 | 7 | — |
| K8 | OK | top wheel, push | PB14 | 8 | 0x0E |
| K9 | LEFT | top wheel, turn left | PB13 | 9 | — |

The wheel is not an encoder: it is wired as three plain GPIO keys, so turning
it produces the same debounced press events as a front-panel button.  The
labels above are the printed legends; the custom firmware's `key_name()`
maps the codes to those names.

The debounce counters live at `0x20001EBF..0x20001EC7`; the key code tables are
`0x080349E4` (short codes), `0x080349F8` (port bases) and `0x08034A1C`
(bit masks).  Key events go through `queue_key_events` to `task_key`, which
dispatches through the 14-entry table at `0x0802DCA8`.

## 4. SPI3 / W25Q64

| Signal | Pin |
| --- | --- |
| SCK | PC10 |
| MISO | PC11 |
| MOSI | PC12 |
| CS | PD12 (GPIO, active low) |

`FUN_08024C34` initialises SPI3 and reads the flash ID with command `0x90`
(manufacturer/device ID).  Other SPI3 helpers implement the standard NOR
command set:

| Function | Command | Operation |
| --- | --- | --- |
| `0x08024B88` | `0x20` | sector erase |
| `0x08024BD4` | `0x90` | read manufacturer/device ID |
| `0x08024D40` | `0x03` | read data |
| `0x08024DF4` | `0x05` | read status / wait busy |
| `0x08024E44` | `0x02` | page program |

The `2:/` and `3:/` FatFs volumes and the `/LOGO/LOGODSO-510.jpg` string refer
to this flash and/or an SD card.

## 5. XMC / LCD (8080 bus)

The LCD is memory-mapped through XMC bank 1:

| Item | Address / value |
| --- | --- |
| XMC register block | `0xA0000000` |
| XMC bank 1 window | `0x60000000` |
| LCD command register | `0x6001FFFE` (A17 = 0) |
| LCD data register | `0x60020000` (A17 = 1) |
| `BK1CTRL1` | `0x5010` then `|= 1` (16-bit SRAM, write enable, extended write timing) |
| `BK1TMG1` | `0x02020424` |
| `BK1TMGWR1` | `0x02020202` |
| `EXT1` | `(old & ~0xFF00) | 0x08` |

The command stream recovered from `main` at `0x080296CC..0x08029840` is an
ST7789-class init sequence:

```
0x11                       sleep out (120 ms delay)
0x36 0x00                  MADCTL
0x3A 0x05                  COLMOD = 16 bpp
0xB2 0C 0C 00 33 33        PORCTRL
0xB7 35                    GATECTRL
0xBB 28                    VCOM
0xC0 2C                    LCMCTRL
0xC2 01                    VDVVRHEN
0xC3 0B                    VRHS
0xC4 20                    VDVS
0xC6 0F                    FRCTRL2
0xD0 A4 A1                 PWCTRL1
0xE0 D0 01 08 0F 11 2A 36 55 44 3A 0B 06 11 20   positive gamma
0xE1 D0 02 07 0A 0B 18 34 43 4A 2B 1B 1C 22 1F   negative gamma
0x29                       display on
0x2C                       RAMWR (followed by a window + pixel fill)
0x36 0x60                  MADCTL = landscape (MX|MV)
```

The app then sets a window with `0x2A`/`0x2B` and writes pixels with `0x2C`.
DMA1 channel 2 is configured with `PADDR = 0x60020000` and `MADDR` pointing at
the RAM framebuffer, so the same 8080 data register can be fed by DMA.

## 6. External ADC / scope front end

| Signal | Pin / peripheral |
| --- | --- |
| 8-bit sample data | PB0–PB7 (`GPIOB.IDT`, read by DMA) |
| sample clock | PB8 = `TMR4_CH3` AF output |
| trigger | PA0 = `EXINT0` input (see [`trigger.md`](trigger.md): the ISR exists
  but no code in the image ever arms the line) |
| capture DMA | DMA1 C3, C5, C7; DMA2 C1, C2 |
| timing | TMR3, TMR4, TMR5, TMR8 |
| trigger/holdoff | TMR12, TMR13, TMR8 |

The DMA streams read `0x40010C08` (`GPIOB.IDT`) into a 30100-byte sample buffer
at `0x20000280` (30100 = `0x7594` samples).  The fast path (`FUN_0801AD00`)
sets up four interleaved DMA channels of 7525 samples each; the slow path
(`FUN_0801A95C`) uses one DMA channel and TMR3.  The `EXINT0` handler
(`0x08009360`) would place the trigger point by retiming TMR12, and `task_osc`
does the same from a software scan of the buffer - details, the settings map and
the evidence that `EXINT0` is never enabled are in [`trigger.md`](trigger.md).

This matches a 48 MSa/s equivalent-time/interleaved capture scheme: the MCU
clocks the external ADC and reads its parallel bus, while the FPGA/ADC does the
actual sampling.

## 7. Signal generator / DAC

| Item | Value |
| --- | --- |
| DAC1 output | PA4 (analog) |
| DAC2 output | PA5 (analog) |
| DAC data register | `0x40007408` (`D1DTH12R`) |
| DAC control | `0x1007` (D1EN, D1OBDIS, D1TRGEN, D1DMAEN) |
| trigger timer | TMR6, `CTRL2.MMS = update` |
| DMA | DMA2 channel 3, 100 halfwords, circular, memory increment |
| wave table | 100 samples at `0x200002EA` |
| frequency | `f = 240 MHz / (PSC+1) / (ARR+1) / 100`, ARR = 1 for f >= 20 Hz |

`FUN_0801B80C` (`siggen_apply_tim6_dac`) computes the TMR6 prescaler from the
requested frequency; `FUN_0801B8DC` configures the DAC, DMA2 C3 and PA4.

## 8. Battery / power monitor

`FUN_08009408` runs from the 1 s timer:

- Reads `GPIOA.IDT` bit 8 (PA8) as charger/USB presence.
- Configures ADC1: `SPT1 |= 0xE00`, `OSQ3 = 13`, `CTRL2 |= 0x400000`,
  starts conversion and reads `ADC1.ODT`.
- ADC1 therefore samples channel 13 (the battery divider) and the result is
  used to drive the battery icon / low-battery warning.
- Scaling and table: `v = raw * 3.3 / 4095 * 2` (doubles, constant at
  `0x08009738`; the `* 2` is an inlined `__aeabi_dadd(x, x)`), then
  `v > 4.06` -> 100 %, `> 3.98` -> 90, `> 3.92` -> 80, `> 3.87` -> 70,
  `> 3.82` -> 60, `> 3.79` -> 50, `> 3.77` -> 40, `> 3.74` -> 30, `> 3.68`
  -> 15, else 5.  While the charger is present the ADC is skipped and 100 % is
  stored.  The percentage is only allowed to drop (`min()` against the stored
  value) until the next charge.
- That implies a 2:1 divider with a 3.3 V reference (6.6 V full scale).
  Measured on hardware the scale is ~8 % high: a fully charged pack reads raw
  ~2770, so the custom firmware uses `BATTERY_FULLSCALE_MV = 6200`
  (`4095 * 4200 / 2770`) in `src/dso510/dso510.h`.  The `house` task samples the
  ADC once per second (`battery_init()` / `battery_read()` in `src/dso510/dso510.c`).

## 9. USB / IAP

The original application includes a USB FS mass-storage implementation
(`USBFS` base `0x40005C00`, IRQ 20).  The INQUIRY strings are `AT32 Disk0` /
`2.00`, and the update path is the vendor IAP: hold OK+Power at boot, connect
USB, and copy the app `.bin` to the `IAP` drive.  The custom firmware now uses
the same USB FS peripheral for a CDC-ACM console (2e3c:5740, `/dev/ttyACM0`);
the vendor USB MSC code is only needed when running the stock app.

The bootloader is the AT32 MSC-IAP demo layout: the application starts at
`0x08007000`, and the 2 KiB sector immediately before it (`0x08006800`) holds
the upgrade flag `0x41544B38` ("ATK8").  The bootloader jumps to the app only
when that word is present and no key is held; otherwise it stays in IAP.
Erasing the flag page and resetting therefore enters IAP without a key:
`custom-fw` exposes this as the serial `iap` command (and prints the flag with
`iapflag`).

## 10. Other peripherals

| Peripheral | Use |
| --- | --- |
| `TMR1` | scope measurement / PWM helper |
| `TMR9`, `TMR11`, `TMR14` | PWM on PA2/PA3/PA7/PB9 (backlight / analog controls) |
| `TMR2` | frequency counter input (`TIM2_CNT` read by the 10 ms timer) |
| `SPI3` | W25Q64 |
| `ADC1` | battery monitor (channel 13) |
| `DAC` | signal generator (channels 1/2 on PA4/PA5) |
| `XMC` | LCD 8080 bus |
| `USBFS` | IAP / MSC |
| `FLASH` | settings page at `0x08006000`, option-byte code in `low_level_init` |

## 11. Reproducing the map

```sh
# full disassembly at the real base
bash tools/re/disasm.sh

# GPIO init recovery (port, pin, mode, pull, drive)
python3 tools/re/fw-gpio.py

# SVD-annotated peripheral register access summary
python3 tools/re/fw-peripherals.py --detail docs/notes/peripheral-access.txt

# vectors, image hash
python3 tools/re/fw-vectors.py
```
