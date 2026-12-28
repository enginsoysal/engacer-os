# X36.11 · CRT hardware exception signals

Source ff10175ea942ab34e33c3d4b8f2737fd89aa119f, development ESP 31919bdc44c6c9d7c6342f14d87e20d9. Four QEMU development boots, no observed 1117. No ISO.

[Guest observations](signals/README.md) measured eight software raises in each of four processes, including independent per-thread action, default search, ignored signals, callback reset and SIG_ERR. Floating divide and stack check delivered 0x83 and 0x8a. A preflight review corrected stack check before QEMU. 174 altered records or topologies rejected. The hosted check covers 13 classifications and three compiled mutations. X24 thread regression detected 21 mutations. The former amd64 guard is replaced for this scope. Limited to SIGILL, SIGSEGV and SIGFPE, without a general asynchronous signal service. See [Microsoft exception classes](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/seh-filter-dll-seh-filter-exe?view=msvc-180).

[Original helpers](vendor/README.md) stopped at msvcrt.dll!exit on lookup 94. Both jobs ended with code 2, neither product registered. Another 30 altered records rejected. Replay with python -B signals/verify.py and python -B vendor/verify.py.
