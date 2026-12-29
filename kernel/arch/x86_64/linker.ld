ENTRY(kernel_main)
PHDRS { text PT_LOAD FLAGS(5); rodata PT_LOAD FLAGS(4); data PT_LOAD FLAGS(6); }
SECTIONS {
  . = 0x200000;
  __text_start = .;
  .text : { *(.text .text.*) } :text
  . = ALIGN(4096);
  __text_end = .;
  /* The installed PE mapping replaces 0x400000..0x57ffff. Keep the
     entire read-only segment after the hole, with its own R/NX pages. */
  ASSERT(!DEFINED(engacer_fixed_pe_installed) || __text_end <= 0x400000, "Kernel text exceeds the fixed PE window")
  . = DEFINED(engacer_fixed_pe_installed) ? 0x580000 : .;
  __rodata_start = .;
  .rodata : { *(.rodata .rodata.*) } :rodata
  . = ALIGN(4096);
  __rodata_end = .;
  ASSERT(!DEFINED(engacer_fixed_pe_installed) || __rodata_start >= 0x580000, "Kernel constants overlap the fixed PE window")
  .data : { *(.data .data.*) } :data
  .bss : { *(COMMON) *(.bss .bss.*) } :data
  /DISCARD/ : { *(.eh_frame*) *(.comment*) *(.note*) }
}
