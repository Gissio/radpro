/* Programs run from RAM by the bootloader, on devices with USB. LOADER_BASE is
   BOOTLOADER_PROGRAM_BASE of the device, and is set in platformio.ini. */

ENTRY(loaderVectorTable)

MEMORY
{
  RAM (xrw) : ORIGIN = LOADER_BASE, LENGTH = 7K
}

_estack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
  .text :
  {
    KEEP(*(.loader))
    *(.text*)
    *(.rodata*)
    *(.data*)
    . = ALIGN(4);
  } >RAM

  .bss (NOLOAD) :
  {
    _sbss = .;
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;
  } >RAM

  /DISCARD/ :
  {
    *(.isr_vector)
  }
}
