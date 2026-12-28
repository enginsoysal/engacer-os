# X36.11 · CRT type_info destructor

Source 709d2d2d7dbc3d162aad953f3a44d3fc0bfca067, development ESP b2bdc89ac13ab88b87ed7d48199e5bd7. Four QEMU development boots, no observed 1117. No ISO.

[Guest observations](cache/README.md) measured name cache clearing and actual allocator reuse, guarded neighboring data, empty cache and refusal of the other architecture's decorated name. The old amd64 implementation ignored its input. The test supplies allocated cache storage, not a general RTTI demangler. 190 altered records or topologies rejected.

[Original helpers](vendor/README.md) stopped at msvcrt.dll!_XcptFilter on lookup 93. Both jobs ended with code 2, neither product registered. Another 30 altered records rejected. Replay with python -B cache/verify.py and python -B vendor/verify.py.
