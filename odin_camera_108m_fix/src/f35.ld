SECTIONS {
  . = 0x5b4000;
  .text : {
    *(.text.entry)
    *(.text .text.*)
  }
  .rodata : ALIGN(16) {
    *(.rodata .rodata.*)
  }
  .bss 0x5b1000 (NOLOAD) : {
    *(.bss .bss.* COMMON)
  }
  /DISCARD/ : {
    *(.comment) *(.note*) *(.eh_frame*) *(.ARM.*)
  }
}
