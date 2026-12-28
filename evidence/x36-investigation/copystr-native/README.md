# X36.11 · CRT string copies

Source 88d023421fa797bde75995c38df6ec7969b9f89d, development ESP 76f6d339ae2968fe9478630ddd017fc1. Four development boots plus two diagnostic boots, no observed 1117. No ISO.

[Copy tests](copies/README.md) verified byte and UTF-16 copies, concatenation and counted copies across pages, including truncation without NUL and zero padding. 478 altered observations or topologies rejected. The hosted check compared 6,144 guarded buffers and detected four mutations.

[Original helpers](vendor/README.md) reached lookup 90 and exited without a missing symbol marker. The original logger excluded decorated names. [Diagnostic repeat](diagnostic/README.md) on 67d3f2aab96de8e6cceaf3ef836981088fa549ef, ESP 022434d35139786173bc4738475b7037, changed logging only. Both reported msvcrt.dll!?terminate@@YAXXZ at lookup 90. Both installer jobs ended with code 2, neither product registered. Another 60 altered observations rejected. Run python -B verify.py in each of copies, vendor and diagnostic.
