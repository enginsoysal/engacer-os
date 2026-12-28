# X36.11 · Default CRT process termination

Source 8037bd7ec6f0e6a4beb2ff662736da36ca739a9e, development ESP b582e9817ae9e6a8b7865a0e90dd6ab9. Four QEMU development boots, no observed 1117. No ISO.

[Guest observations](exits/README.md) measured 3, 3, 228, 3 on each ABI. The default C++ terminate and abort paths exited with status 3. Worker _exit and terminate ended the entire process. No return marker appeared on disk. 90 altered observations or topologies rejected. The prior amd64 implementation led to an unsupported guard. The new implementation covers the default policy without custom termination hooks, SIGABRT handlers or Windows error reporting.

[Original helpers](vendor/README.md) stopped at msvcrt.dll!??1type_info@@UAE@XZ on lookup 91. Both jobs ended with code 2, neither product registered. Another 30 altered records rejected. Replay with python -B exits/verify.py and python -B vendor/verify.py.
