# X36.11 · CRT byte strings

Source c1182c6564e87cb0a252db3128b728295528c4bb, development ESP 6dc7cd478827c2f978c1c2a2693b866d. Four boots. No observed 1117. No ISO.

[Guest observations](strings/README.md) verified six cdecl operations, a repeated prefix with a match at 4095, a difference at 8192, all 128 high byte values and terminator cases. 578 altered records or topologies rejected. The hosted simulation compared 4,096 pairs and detected four mutations. The first compilation stopped on a duplicate identifier for two comparison APIs, now separated.

[Original helpers](vendor/README.md) stopped at msvcrt.dll!wcsstr on lookup 82. Both jobs ended with code 2, neither product registered. Another 30 altered records rejected. Replay with python -B strings/verify.py and python -B vendor/verify.py.
