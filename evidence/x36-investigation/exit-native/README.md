# X36.11 · CRT exit callbacks

Source 064d159fbe5ff87132fbd200492935696867242e, development ESP 4b7dafae14810871781407ea8b5a0a1f. Four QEMU development boots, no observed 1117. No ISO.

[Guest observations](callbacks/README.md) measured the sequences 3241, 32415, no callback and 3241 on each ABI. Eight process results and V6 records confirmed reverse order, registration during cleanup, returning from _cexit and skipping callbacks on _exit. The registration list currently holds 64 entries. No i386 stdio buffering claim. 146 altered records or topologies rejected.

[Original helpers](vendor/README.md) stopped at msvcrt.dll!_acmdln on lookup 95. Both jobs ended with code 2, neither product registered. Another 30 altered records rejected. Replay with python -B callbacks/verify.py and python -B vendor/verify.py.
