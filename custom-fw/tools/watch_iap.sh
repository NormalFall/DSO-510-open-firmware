#!/usr/bin/env bash
# Watch for the DSO-510 IAP USB volume ("Msc iap").
# Run this in one terminal, then send `iap` on the serial console.
set -u

echo "Waiting for the 'Msc iap' volume (Ctrl-C to stop)..."
for _ in $(seq 1 120); do
  if lsblk -no LABEL 2>/dev/null | grep -qx 'Msc iap'; then
    echo
    echo "IAP volume appeared:"
    lsblk -o NAME,SIZE,FSTYPE,LABEL,MOUNTPOINTS | grep -E 'NAME|iap'
    echo
    echo "Mount it, then copy the image:"
    echo "  cp --no-preserve=mode,ownership,timestamps \\"
    echo "     build/dso510-custom.bin /run/media/\$USER/DSO-510/"
    echo "  sync"
    exit 0
  fi
  if lsusb 2>/dev/null | grep -q '2e3c:5720'; then
    echo "AT32 USB device seen, waiting for the FAT volume..."
  fi
  sleep 0.5
done

echo "Timed out: no 'Msc iap' volume."
exit 1
