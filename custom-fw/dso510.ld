/*
 * DSO-510 custom firmware linker script.
 *
 * The vendor IAP bootloader occupies 0x08000000..0x08006FFF and keeps the
 * settings page at 0x08006000.  The application is linked at 0x08007000, with
 * its vector table at the very beginning of the image.
 */

ENTRY(Reset_Handler)

MEMORY
{
  FLASH (rx)  : ORIGIN = 0x08007000, LENGTH = 0x60000
  RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 0x38000
}

_estack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
  .text :
  {
    . = ALIGN(4);
    KEEP(*(.vectors))
    *(.text*)
    *(.rodata*)
    . = ALIGN(4);
  } > FLASH

  .ARM.exidx :
  {
    *(.ARM.exidx*)
    *(.gnu.linkonce.armexidx.*)
  } > FLASH

  .data :
  {
    . = ALIGN(4);
    _sdata = .;
    *(.data*)
    . = ALIGN(4);
    _edata = .;
  } > RAM AT > FLASH
  _sidata = LOADADDR(.data);

  .ramfunc :
  {
    . = ALIGN(4);
    _sramfunc = .;
    KEEP(*(.ramfunc))
    KEEP(*(.ramfunc*))
    . = ALIGN(4);
    _eramfunc = .;
  } > RAM AT > FLASH
  _siramfunc = LOADADDR(.ramfunc);

  .bss (NOLOAD) :
  {
    . = ALIGN(4);
    _sbss = .;
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;
  } > RAM

  .noinit (NOLOAD) :
  {
    . = ALIGN(4);
    _snoinit = .;
    KEEP(*(.noinit*))
    . = ALIGN(4);
    _enoinit = .;
  } > RAM

  PROVIDE(end = _ebss);

  /DISCARD/ :
  {
    *(.comment)
    *(.note*)
  }
}
