/* Programs run from RAM by the bootloader, on devices with USB. The origin is
   BOOTLOADER_PROGRAM_BASE in gc01.h. */

ENTRY(loaderVectorTable)

MEMORY
{
  RAM (xrw) : ORIGIN = 0x20003400, LENGTH = 7K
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
