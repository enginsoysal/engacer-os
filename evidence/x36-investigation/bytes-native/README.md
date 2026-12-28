# X36.11 · CRT byte operations

Source f4076254c5e69dce9ef559a9c38f1a448adb6d03, development ESP f03432c25e9e316f2ca5942380f1ab83. Four boots. No observed 1117. No ISO.

[Guest observations](buffers/README.md) verified memcpy, memmove, memset and memcmp with five 8,704-byte snapshots per process, overlapping movement in both directions, guards and zero lengths. 270 altered records or topologies rejected. The hosted simulation compared 6,000 lengths and detected four mutations. The first compilation stopped on a duplicate identifier for file and memory moves. This build uses distinct symbols.

[Original helpers](vendor/README.md) stopped at msvcrt.dll!_CxxThrowException on lookup 79. Both jobs ended with code 2, neither product registered. Thunderbird had two identical CPU samples in one process. Another 30 altered records rejected. Replay with python -B buffers/verify.py and python -B vendor/verify.py.
