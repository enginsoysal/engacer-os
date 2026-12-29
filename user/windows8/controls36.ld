SECTIONS {
 . = 0x40100000;
 .text : { KEEP(*(.exports)) *(.text*) *(.rodata*) }
 ASSERT(. <= 0x40140000, "i386 UI code overflow")
 . = 0x40140000;
 .state (NOLOAD) : { KEEP(*(.bridge)) *(.bss*) }
 ASSERT(. <= 0x40150000, "i386 UI data overflow")
 .data : { *(.data*) }
 ASSERT(SIZEOF(.data) == 0, "use zero-initialized state")
 /DISCARD/ : { *(.comment) *(.note*) *(.llvm_addrsig) }
}
