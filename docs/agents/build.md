# Build, flash, update

Back to [AGENTS.md](../../AGENTS.md).

## Quick start

```sh
cd /home/normal/Code/DSO510
nix develop                  # arm-none-eabi-gcc, ghidra, pyghidra, ...

cd custom-fw
make                         # build/dso510-custom.{elf,bin,hex,map}
make report                  # size/SHA-256/sections/.ramfunc/free RAM
make update PORT=/dev/ttyACM0
# or: python3 tools/update.py --port /dev/ttyACM0 build/dso510-custom.bin
```

`make report` is also the answer to "what changed in the image?": run it before
and after a change instead of writing numbers into documentation.

The console needs `pyserial` for the host tools:
`nix shell nixpkgs#python3Packages.pyserial`.

## Nix build

```sh
nix build .#custom-fw      # from the repository root
```

Flake sources are filtered by the git index, so **new source files must be
`git add`ed** before `nix build`, otherwise the sandbox build fails with
`No rule to make target 'build/<new>.o'`.  Building in the working tree with
`make` has no such restriction.

## In-app USB CDC updater (recommended)

The app receives the image over USB CDC, stages it in the W25Q64 at
`0x400000`, verifies CRC32, validates the vector table, then a RAM-resident
routine (`ram_program_app`) erases/programs only the application area from
`0x08007000` (rounded up to the next 2 KiB) and jumps to the new app.

- Host script: `custom-fw/tools/update.py`.  It sends the image exactly as
  built (no padding) as `update <len> <crc32>` + binary and rejects images
  outside 4 KiB..`0x45480`.  It drains the boot banner and waits for `>`
  first (see the phantom-RX quirk in [debugging](debugging.md)).
- Staging area: W25Q64 `0x400000..0x445000`.  The stock IAP volume's
  FAT/directory and `Ready.TXT` live at the start and are untouched, but files
  stored in that range may be overwritten.
- Re-test an in-app update end to end after any change to the jump path.
- A successful update prints `update: OK, programming internal flash...`, then
  USB disconnects and re-enumerates as `2e3c:5740` within a few seconds.

## Vendor IAP fallback

1. Power off.
2. Hold **OK** (K8/PB14), press **Power**.
3. Connect USB; a `Msc iap` volume appears.
4. Copy `build/dso510-custom.bin` to it.
5. Keep OK held until the update finishes.

`custom-fw/flash.sh` and `tools/watch_iap.sh` help with this.  The physical key
path is always available if the app is bricked (unless the device is hung so
hard that the power button does not respond; then disconnect battery/USB).

The flashing rules (app area only, no padding, no `boot*`/`reset*` commands,
self-contained `ram_program_app`) are in the hard-rules list of
[AGENTS.md](../../AGENTS.md).
