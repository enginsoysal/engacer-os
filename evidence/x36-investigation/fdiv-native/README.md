# X36.11 · Process-local i386 FDIV state

Source 5a5a959cf8682524b066de74bcd37833162d298c, development ESP dee2c3ffe62ce758ac7507e3ffb39975. Four QEMU development boots. No observed 1117. No ISO.

[Guest observations](flag/README.md) include independent x87 arithmetic, writes and repeat lookup in two i386 processes and error 127 in two AMD64 processes. This tests the data export on modern hardware. No claim of supporting an affected Pentium. 40 altered reports and two incorrect topologies rejected. The X26 simulated regression rejected 23 mutations.

[Rejected build](../fdiv-rejected/README.md) hit two double faults. The new pe32_start1410 prologue at 0x302cfd reserves 0x378 bytes instead of 0xee8 during image loading. The same test binaries ran. Both [original helpers](vendor/README.md) reached 100 requests and stopped at msvcrt.dll!__p__commode. Neither installed. Two successful helper starts do not establish a general interrupt stack bound. Replay with python -B flag/verify.py and python -B vendor/verify.py.
