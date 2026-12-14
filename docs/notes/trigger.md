# Trigger path in the stock firmware (`APP_DSO-510_V2.0.5_250114.bin`, base 0x08007000)

Findings from decompiling the vendor image.  Short version: **the stock firmware
contains a complete PA0/`EXINT0` hardware-trigger implementation, but nothing in
the image ever enables it.**  The trigger that actually runs is the software one
in `task_osc`.  Everything below is verified against the image; the arithmetic of
the trigger *placement* is only partly recovered (see "Open questions").

## State variables

The scope state block starts at `0x200000e8` (fields are reached as offsets from
it, which is why Ghidra shows `DAT_200000ec`, `DAT_20000286`, ...).

| Address | Type | Meaning |
| --- | --- | --- |
| `0x200000ec` | u8 | trigger mode; `2` = triggered acquisition |
| `0x200000ed` | u8 | edge: `0` = rising, `!= 0` = falling |
| `0x200000ee` | int | trigger position setting (`ee * 100 + 15000` samples) |
| `0x200000f0` | int16 | trigger level in counts around mid-scale, clamped -100..+100; samples are compared against `level + 0x80` |
| `0x200000f5` | u8 | acquisition armed / running flag |
| `0x20000280` | u8[30100] | sample buffer (`0x7594` samples, written by DMA from `GPIOB.IDT`) |
| `0x20000284` | u8 | acquisition state machine (1 = setup, 2 = record done, 3/4/5 = software trigger scan) |
| `0x20000286/288/28a` | u16 | trigger position / record progress |
| `0x20000296` | u16 | pre-trigger (sample position) counter |

Settings come from the internal-flash settings page at `0x08006000`, loaded by
`FUN_0802a440` at boot:

| Setting | Flash | RAM |
| --- | --- | --- |
| trigger mode | `0x08006004 + 1` | `0x200000ec` |
| trigger edge | `0x08006004 + 2` | `0x200000ed` |
| timebase index | `0x08006004 + 3` | `0x200000f4` (27 timebases) |
| trigger position | `0x0800600c` | `0x200000ee` |
| trigger level | (not stored) | `0x200000f0`, RAM only, moved by UP/DOWN |

## Hardware trigger: `EXINT0_IRQHandler` @ `0x08009360` (IRQ 6)

```c
if ((EXINT_INTSTS & 1) == 0) return;              // 0x40010414
if (state[0x04] /*0x200000ec*/ == 2) {
  rem = *(u16 *)0x20000296;                       // wanted pre-trigger count
  if (rem && (0x7594 - DMA1_C7_CNT) < rem) {      // 0x40020084 = samples so far
    rem -= 0x7594 - DMA1_C7_CNT;
    TMR12->PR    = 0x7594 - rem;                  // 0x4000182c
    TMR12->DIV   = 0;                             // 0x40001828
    TMR12->SWEVT |= 1;                            // 0x40001814 (reload)
  }
  TMR12->CTRL1 |= 1;                              // 0x40001800, start holdoff timer
  state[0x0d] /*0x200000f5*/ = 0;                 // no longer "armed"
}
EXINT->INTEN   = 0;                               // 0x40010400
EXINT->EVTEN   = 0;                               // 0x40010404
EXINT->POLCFG1 = 0;                               // 0x40010408
EXINT->POLCFG2 = 0;                               // 0x4001040c
EXINT->INTSTS  = 0xFFFFF;                         // 0x40010414
```

So the ISR is a hardware-trigger placement: the FPGA/ADC asserts PA0, the MCU
reads how far the DMA has got and retimes `TMR12` so the trigger lands at the
requested screen position, then **disarms the line** (one-shot).

`TMR12` (`0x40001800`) is the trigger/holdoff timer.  `FUN_0801a95c` programs it
in trigger mode (`0x200000ec == 2`) right after the DMA setup:

- `PR = 0x7594 - trigger_position` (`0x3aca` = 15050 for timebases 4..17,
  `ee * 100 + 15000` for timebases >= 0x12),
- `DIV = 0`, `SWEVT`, `IDEN |= 1` (overflow IRQ), `STCTRL = (STCTRL & ~0x77) | 5`
  (slave/trigger mode, clocked by the sample clock), `CVAL = 0`,
- NVIC IRQ 43 enabled: `ISER1 = 0x800`,
- then `TMR4->CTRL1 |= 1` starts the sample clock.

`TMR8_BRK_TMR12_IRQHandler` (`0x0801c84c`) clears the TMR12 flag and, when the
armed flag is already clear, stops the sample clock (`TMR4->CTRL1 &= ~1`) and sets
state 2 = record complete.

## Software trigger: `task_osc` @ `0x0802dce0`

For a running acquisition in trigger mode with timebase index `>= 4`, `task_osc`
polls the DMA buffer as it fills and runs a 5 -> 4 -> 3 state machine: in state 5
it waits for the sample to cross `level + 0x80` on one side, in state 4 for the
crossing on the other side (edge polarity from `0x200000ed`); in state 3 it
applies the *same* `TMR12->PR = 0x7594 - rem` / `SWEVT` / `CTRL1 |= 1` sequence as
the EXINT0 ISR and clears the armed flag.  This runs in real time only because
those timebases sample slowly enough.

For the four fastest timebases (`0x200000f4 < 4`, the 4-channel interleaved path
in `FUN_0801ad00`: DMA1 C3/C5 + DMA2 C1/C2, 7525 samples each) `task_osc`
deliberately skips the software scan; there the record can only be completed by
the `TMR12` holdoff timer.

## UI / strings

- `Edge:` (referenced at `0x08012180`), localized `Auto` / `Normal` / `Single`,
  `Await Trigger...` (`0x0804a50f`, posted as display event 3 by the RUN key).
- `FUN_08019b68` draws the trigger level as a horizontal line at
  `y = 0xdc - (level + 100)` plus a `%2fmV` readout.
- Key dispatch (`0x0802dca4`): code 1 -> `0x0800accd`, 2 RUN -> `0x0800af01`,
  3 UP -> `0x0800b0f9`, 4 DOWN -> `0x08009fc1`, 5 MODE -> `0x0800aba1`,
  6 AUTO -> `0x08009789`, 7 RIGHT -> `0x0800ace5`, 8 OK -> `0x08009985`,
  9 LEFT -> `0x0800a689`.
- UP/DOWN (`key_handler_03`/`_04`) move `0x200000f0` by one count, clamped to
  -100..+100; the STEP path converts through the per-range float at
  `0x0800b6cc + (range % 3) * 4`.
- RUN (`key_handler_02`) toggles `0x200000f5`, calls `FUN_08015b64()` to arm, and
  posts display event 3 when `0x200000ec == 2` (the "Await Trigger..." banner).

## Nothing ever arms `EXINT0`

Evidence (whole-image scans, not just the analysed function list):

- the only accesses to EXINT (`0x40010400..0x4001041f`) are inside that ISR, and
  every one of them writes `0` (INTEN, EVTEN, POLCFG1, POLCFG2);
- NVIC IRQ 6 is never enabled.  `ISER0` is written with `0x1000`, `0x100000`,
  `0x20000`, `0x20000000`, `0x8000`; `ISER1` with `0x800` (IRQ 43, TMR12) and
  `0x1000` (IRQ 44, TMR13).  No `0x40`;
- no `0x40010400`/`0x40010410` literal exists, and an exhaustive `movt rd,#0x4001`
  + `movw` scan finds only the ISR using `0x400104..` (the other hits are
  GPIOA..GPIOD, ADC1, TMR1, TMR9).

`PA0` *is* configured as an input (GPIO init around `0x0802a62e`), so the pin is
wired but read by nobody.  Conclusion: the hardware-trigger path is dead code in
this build; the working trigger is the software scan + `TMR12` placement.

## Open questions

1. Is PA0 actually driven by the FPGA on the DSO-510, or is this dead code kept
   from a sibling model?  Test on hardware: poll `GPIOA.IDT bit 0` (or enable
   `EXINT0` and count edges) while `siggen` drives the probe / during a capture.
   Our `custom-fw/src/dso510/scope.c` already configures PA0 as a floating input.
2. Exact placement arithmetic: how `0x20000296`, the DMA `CNT` snapshot and the
   `TMR12` reload combine into the final trigger index in the 30100-sample buffer
   (`0x20000286/288/28a`), including the fast 4-channel interleave.
3. Whether the fastest timebases really end up unaligned in trigger mode (they
   should, given (1) and the skipped software scan), and what the vendor UI shows
   in that case (`Await Trigger...` forever?).

## Tooling added while investigating

`tools/ghidra/scripts/RefsTo.java` (xrefs to an address incl. containing
function), `DumpCode.java` (disassembly for an address range),
`DecompileContaining.java` (decompile the function containing an address).
