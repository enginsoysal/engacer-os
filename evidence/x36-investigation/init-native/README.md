# X36.11 · Native CRT initializer tables

Source 755108606f30d94f216d97f6fe8c0e224abea138, development ESP 3428464706597838a646042d1ae4eb6c. Four QEMU development boots, no observed 1117. No ISO.

[Guest observations](tables/README.md) measured 17 callback markers in each of four processes. Nested tables, skipped null entries, empty ranges and both positive and negative error returns were exercised. 112 altered records or topologies rejected. The hosted X26 loader regression detected 23 compiled mutations.

[Original helpers](vendor/README.md) stopped at msvcrt.dll!__setusermatherr on lookup 98. Both jobs ended with code 2, neither product registered. Another 30 altered records rejected. Replay with python -B tables/verify.py and python -B vendor/verify.py.
