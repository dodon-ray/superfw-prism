ENTRY(flash_save_empty)
SECTIONS
{
  . = 0x08067660;
  .text : {
    KEEP(*(.fn_empty))
    . = 0x80;
    KEEP(*(.fn_read))
    . = 0x1B8;
    KEEP(*(.fn_patch))
    *(.text.*)
    *(.text)
  }
  /DISCARD/ : { *(.comment) *(.ARM.attributes) }
}
