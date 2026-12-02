ENTRY(kernel_main)
PHDRS { text PT_LOAD FLAGS(5); rodata PT_LOAD FLAGS(4); data PT_LOAD FLAGS(6); }
SECTIONS {
  . = 0x200000;
  __text_start = .;
  .text : { *(.text .text.*) } :text
  . = ALIGN(4096);
  __text_end = .;
  /* The M14 fixed PE window lies inside the reserved physical ELF span. */
  ASSERT(!DEFINED(engacer_fixed_pe_window) || . <= 0x400000, "Kernel text exceeds the fixed PE window")
  . = DEFINED(engacer_fixed_pe_window) ? 0x440000 : .;
  __rodata_start = .;
  .rodata : { *(.rodata .rodata.*) } :rodata
  . = ALIGN(4096);
  __rodata_end = .;
  .data : { *(.data .data.*) } :data
  .bss : { *(COMMON) *(.bss .bss.*) } :data
  /DISCARD/ : { *(.eh_frame*) *(.comment*) *(.note*) }
}
