# X36.11 · C++ EH3 catch dispatch

Source 7414fede5c802c3312dfc0a56272f9edeee330aa, development ESP e6062141caf295bcfedb09cb8775d805. Six QEMU development boots, no observed 1117. No ISO.

[Eight guest processes](cpp/README.md) used compiler-emitted EH3 tables, two architectures and two import names. Records include normal control flow, catching an integer by value, declining a double and taking catch-all, two destructors and order. The i386 standalone host reference ended in 0xe06d7363. AMD64 in Engacer shares an address for two handler names that differ on Windows. The successful guest cases do not establish full equivalence. Rethrow, virtual bases, custom copy constructors, nested throws and older metadata formats remain unverified. The i386 matcher declines virtual-base and custom-copy cases. 132 altered records and four incorrect topologies rejected.

The first X26 host compile lacked the nested source include. The repaired test harness in this commit embeds it and rejected 23 mutations. Both [original helpers](vendor/README.md) reached 107 requests and stopped at msvcrt.dll!_purecall. Neither installed. 30 altered records rejected. Replay with python -B cpp/verify.py and python -B vendor/verify.py.
