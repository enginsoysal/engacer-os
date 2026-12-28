# X36.11 · CRT UTF-16 strings

Source 80e58c290532d1ae46a10057f0aac106eb145b01, development ESP af267c47e98feecbf0fe481847376ff5. Four boots. No observed 1117. No ISO.

[Guest observations](wide/README.md) verified wcslen, wcscmp and wcsstr. Includes a surrogate pair across pages, isolated code units, empty strings, 64 search positions and a difference at index 4096. 186 altered records or topologies rejected. The hosted simulation compared 4,096 UTF-16 pairs and detected three mutations. The byte-string regression was rerun separately. These APIs operate on code units without locale collation.

[Original helpers](vendor/README.md) stopped at msvcrt.dll!_beginthreadex on lookup 86. Both jobs ended with code 2, neither product registered. Another 30 altered records rejected. Replay with python -B wide/verify.py and python -B vendor/verify.py.
