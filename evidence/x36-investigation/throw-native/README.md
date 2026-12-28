# X36.11 · C++ throw delivery

Source 72854af18b798847e315aa98f6ccb89b4c78eee4, development ESP 8b1a9d478a52fce2d0cd0db7c19e452b. Four boots. No observed 1117. No ISO.

[Guest observations](throws/README.md) verified compiler-generated throws using the documented forwarding probe and minimal test type_info. Top-level filters observed the object, ThrowInfo and 3/4 parameters, including the x64 image base. The noncontinuable exception terminated with 0xe06d7363 with and without a filter. This proves throw delivery only. No i386 catch matching, destructor unwinding or rethrow support is claimed. 74 altered records or topologies rejected. The hosted simulation detected 23 mutations.

[Original helpers](vendor/README.md) stopped at msvcrt.dll!strstr on lookup 81. Both jobs ended with code 2, neither product registered. Another 30 altered records rejected. Replay with python -B throws/verify.py and python -B vendor/verify.py.
