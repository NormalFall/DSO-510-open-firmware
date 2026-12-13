#!/usr/bin/env bash
#
# Copy the custom firmware to the DSO-510 IAP volume and print the
# "don't get stuck" instructions.
#
# Usage:
#   ./flash.sh [firmware.bin] [mountpoint]
#
# Default firmware: build/dso510-custom.bin
# Default mountpoint: auto-detect /run/media/$USER/* containing Ready.TXT

set -euo pipefail

FW="${1:-build/dso510-custom.bin}"
MNT="${2:-}"

if [[ ! -f "$FW" ]]; then
  echo "firmware not found: $FW" >&2
  exit 1
fi

if [[ -z "$MNT" ]]; then
  for d in /run/media/"${USER:-$(id -un)}"/*; do
    [[ -d "$d" && -f "$d/Ready.TXT" ]] || continue
    MNT="$d"
    break
  done
fi

if [[ -z "$MNT" || ! -d "$MNT" ]]; then
  cat >&2 <<EOF
IAP volume not found.

1. Power the scope off (K1 / power button).
2. Hold OK, then press Power.
3. Connect USB and wait for the "Msc iap" / DSO-510 volume.
4. Re-run this script.
EOF
  exit 1
fi

if [[ ! -f "$MNT/Ready.TXT" ]]; then
  echo "warning: $MNT/Ready.TXT is missing; is the device really in IAP mode?" >&2
fi

DEST="$MNT/$(basename "$FW")"
echo "copying $FW -> $DEST"
# Do not preserve the source permissions: the IAP firmware only recognises a
# normal archive-attribute file, not a read-only one.
cp --no-preserve=mode,ownership,timestamps "$FW" "$DEST"
sync

echo
echo "Firmware copied."
echo
echo "IMPORTANT - keep the device in IAP if you want to flash again:"
echo "  1. HOLD the OK button now and keep holding it."
echo "  2. The IAP will write the image and reset the MCU."
echo "  3. If the IAP volume reappears with Success.TXT, release OK."
echo "     You are still in IAP and can copy another image."
echo "  4. If the custom application starts instead, press K1 to power off,"
echo "     then hold OK + Power to re-enter IAP."
echo
echo "Press Ctrl-C now if you do not want to wait for the status check."
echo

# Wait for the volume to disappear (IAP processing) and optionally reappear.
for _ in $(seq 1 20); do
  sleep 0.5
  if [[ ! -d "$MNT" ]]; then
    echo "IAP volume disappeared - the image is being processed."
    break
  fi
done

for _ in $(seq 1 20); do
  sleep 0.5
  [[ -d "$MNT" ]] || continue
  if [[ -f "$MNT/Success.TXT" ]]; then
    echo "Success.TXT present - still in IAP. Release OK."
    exit 0
  fi
  if [[ -f "$MNT/Failed.TXT" ]]; then
    echo "Failed.TXT present - the image was rejected." >&2
    exit 2
  fi
  if [[ -f "$MNT/Large.TXT" ]]; then
    echo "Large.TXT present - image does not fit the app region." >&2
    exit 2
  fi
done

if [[ -d "$MNT" ]]; then
  echo "Volume is back, but no Success/Failed file was seen."
  echo "Check the LCD/UART; if the custom app is running, power off and"
  echo "hold OK + Power to re-enter IAP."
else
  echo "Volume did not reappear. The custom application is probably running."
  echo "To re-flash: press K1 to power off, then hold OK + Power."
fi
