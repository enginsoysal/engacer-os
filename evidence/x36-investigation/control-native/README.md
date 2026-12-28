# X36.11 · Floating-point control

Source 83e57725b4b2087492ee98d2e78589a008c40208, development ESP bbdbb4fa4660b7f5224a94680925fe91. Four QEMU development boots. No observed 1117. No ISO.

[Guest observations](fp/README.md) compare real FISTP and CVTSD2SI conversions, all four rounding directions, invalid operation mask and restoration in four processes with independent local reference programs. 188 changed records and two incorrect topologies rejected. The X26 simulated regression rejected 23 mutations.

Additional host check from repository root with LLVM on Windows:

    clang -O2 -Iinclude -ffreestanding -fno-stack-protector -nostdlib -fuse-ld=lld evidence/x36-investigation/control-native/fphost36.c -Xlinker /entry:entry -Xlinker /subsystem:console -o fphost36.exe

Exit 0 for 256 combinations. Four separate temporary header changes returned 1. Replace each of ((hw&1)<<4), ((hw&4)<<1) and (mx>>5) individually with zero, or remove the early return for AMD64. This is native host register testing of two branches in one 64-bit executable. Denormal handling and mixed preexisting control states are outside this result.

Both [original helpers](vendor/README.md) reached 105 requests and stopped at msvcrt.dll!_EH_prolog. Neither installed. 30 altered records rejected. Replay with python -B fp/verify.py and python -B vendor/verify.py.
