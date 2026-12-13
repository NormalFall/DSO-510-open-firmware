#!/usr/bin/env bash
# Generate a full Thumb disassembly of the DSO-510 app at its real link address.
set -euo pipefail

FW="${FW:-firmware/stock/APP_DSO-510_V2.0.5_250114.bin}"
BASE="${FW_LOAD_ADDR:-0x08007000}"
OUT="${OUT:-build/dso510.disasm}"

if [[ ! -f "$FW" ]]; then
  echo "firmware not found: $FW" >&2
  exit 1
fi

arm-none-eabi-objdump \
  -D -b binary -marm -Mforce-thumb \
  --adjust-vma="$BASE" \
  "$FW" > "$OUT"

echo "wrote $OUT (base $BASE, $(wc -l < "$OUT") lines)"
