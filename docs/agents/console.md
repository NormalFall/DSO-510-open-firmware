# Console

Back to [AGENTS.md](../../AGENTS.md).

The runtime truth is the `help` command; the full reference is in
`custom-fw/README.md`.  Console is available on USB CDC (`/dev/ttyACM*`,
115200 8N1) and on USART1 PA9 TX / PA10 RX (`uart_putc` writes to both).

Commands that matter for agent workflows:

```text
info        uptime, DMA state, heap free/min-ever
tasks       7 tasks + state/prio/stack high-water marks
keys [flush]  raw pin state of each button / drop queued input events
key [press|release|tap <n|name> | chord]
            inject fake input through the input service (`key` alone prints
            debounced state; names or codes 2..9; PWR refused;
            tools/fake_keys.py scripts it)
flash       W25Q64 JEDEC/MID (must be EF4017/EF16)
selftest    clock / SPI flash / battery / scope / DAC-DMA checks (probes the
            generator path and restores its on/off state)
battery     raw ADC count, ADC-pin mV, pack mV, capacity %, charger
scope [n] [hz]  capture external ADC, prints CSV
scope live [on|off|hz]  status-page preview (15 Hz default, 1..30; reports
            capture count + last rc; off = freeze the last capture)
dacdbg      TMR6/DAC/DMA2 C3 register dump
dacrate     DAC DMA request rate (expect ~100 kHz)
siggen [on|off|<wave> [hz] [mVpp] [duty]]
                signal generator state / configure; waves are
                sine square full revstep saw half lorentz sink;
                off after boot, a wave or 'on' starts it
dump [a] [n]    hex dump internal flash
test [exit|reset|cal|report|ref <mV>|key <n>]
                interactive test page (buttons + probe calibration + loop
                test + trigger test)
shot            stream the framebuffer as raw RGB565 over USB CDC
frontend [n]    analog front-end range code 0..9 (no arg = print state)
coupling [ac|dc]  input coupling: AC (default) or DC (no arg = print state)
cal [clear]     probe calibration applied to captures (no arg = print state)
update <len> <crc32>  stage and program a new app image
```
