SECTIONS {
 . = 0x40002000;
 .text : { KEEP(*(.exports)) *(.text*) *(.rodata*) }
 ASSERT(. <= 0x4000a000, "i386 UI code overflow")
 . = 0x4000a000;
 .state (NOLOAD) : { KEEP(*(.bridge)) *(.bss*) }
 ASSERT(. <= 0x4000c000, "i386 UI data overflow")
 .data : { *(.data*) }
 ASSERT(SIZEOF(.data) == 0, "use zero-initialized state")
 /DISCARD/ : { *(.comment) *(.note*) *(.llvm_addrsig) }
}
