# Installation guide

How to put the custom firmware onto a DSO-510. With a USB cable and about
five minutes, you're done. No programmer, no special hardware.

## What you need

- The DSO-510.
- A USB cable that **transfers data** (a charge-only cable will not work).
- A computer. To build the firmware from source you need **Linux** (the exact
  toolchain per distribution is in step 1). If you already have the firmware
  file `dso510-custom.bin`, steps 3 and 4 work on any operating system: the
  scope simply appears as a USB drive.

## Step 1: Install the build tools (Linux)

Install the cross compiler and `make` for your distribution:

| Distribution | Command |
| --- | --- |
| Nix (any distro) | `nix develop` |
| Debian / Ubuntu | `sudo apt install gcc-arm-none-eabi make` |
| Fedora | `sudo dnf install arm-none-eabi-gcc-cs arm-none-eabi-newlib make` |
| Arch / Manjaro | `sudo pacman -S arm-none-eabi-gcc arm-none-eabi-newlib make` |
| openSUSE | `sudo zypper install arm-none-eabi-gcc-cs arm-none-eabi-newlib make` |

## Step 2: Build the firmware

```sh
git clone <repository-url>
cd DSO510/custom-fw
make
```

This produces one file: **`custom-fw/build/dso510-custom.bin`**. That is the
firmware. That's all you need from the computer. From here on, only the
scope and the USB cable matter.

## Step 3: Put the scope in update mode

This uses the scope's own keys, no software involved:

1. **Power the scope off** (press the Power key).
2. **Press and hold OK**, and keep holding it.
3. **While holding OK, press Power.**
4. **Connect the USB cable** to the computer.

The scope now appears as a USB drive (usually named `Msc iap` or `IAP`,
containing a `Ready.TXT` file). This is FNIRSI's built-in update mode, part of
the original device; it keeps working no matter what firmware is installed.

## Step 4: Copy the firmware onto the drive

Drag and drop, or copy the file to that USB drive:

- the file to copy: `custom-fw/build/dso510-custom.bin`
- the destination: the `Msc iap` / `IAP` drive (a normal file copy, e.g.
  `cp custom-fw/build/dso510-custom.bin /run/media/youruser/IAP/` on Linux)

**Keep holding OK** until the copy finishes and the scope resets. If you let
go too early, nothing bad happens: the scope just waits in update mode and
you copy the file again.

## Step 5: Done

The scope boots the custom firmware. The screen header now reads
**`DSO-510 RTOS`** instead of the original menu, and all the keys still work.

> Once it runs, the firmware also exposes a USB serial console with commands
> to explore the hardware. See [`custom-fw/README.md`](custom-fw/README.md)
> for that. Not needed to keep the firmware installed.

## Flashing the original firmware back

At any time, even if the custom firmware stops working, you can restore the
original. It is stored in this project:

> [firmware/stock/APP_DSO-510_V2.0.5_250114.bin](firmware/stock/APP_DSO-510_V2.0.5_250114.bin)

Same procedure as above: power off, **hold OK**, press **Power**, connect USB,
then copy *that* file onto the `Msc iap` drive instead. When it finishes, the
scope is back to exactly how it was out of the box.

This is always possible because the custom firmware never touches the scope's
original bootloader, which is what provides this update drive.

## If something goes wrong

- **The USB drive never appears**: check the key order, power off first,
  then hold OK, *then* press Power, and only then plug in the cable. Try a
  different data cable.
- **The scope doesn't start the new firmware**: the copy probably didn't
  finish or was saved read-only (the update mode ignores read-only files).
  Go back to step 3 and copy again.
- **The scope looks completely dead**: hold **OK + Power** to re-enter update
  mode and flash any firmware, custom or original. If the power button itself
  is unresponsive, disconnect battery/USB and try again.
