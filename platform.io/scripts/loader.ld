/* Programs run from RAM by the bootloader, which uses the top 512 bytes */

ENTRY(loaderVectorTable)

MEMORY
{
  RAM (xrw) : ORIGIN = 0x20000000, LENGTH = 8K - 512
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
    *(.bss*)
    *(COMMON)
  } >RAM

  /DISCARD/ :
  {
    *(.isr_vector)
  }
}
