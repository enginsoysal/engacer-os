# X36.11 · Software exceptions

Source 857ee3e06464db64c7e62a862de0d7feb35df5c8, development ESP 0e9c237971d8949d4f0eba99dc184e3a. Four boots. No observed 1117. No ISO.

[Guest observations](filters/README.md) confirmed real filter callbacks with 15 random arguments and with none on each ABI. Noncontinuable exceptions ended with 0xe0413102 despite a continuation request. Without a filter both ended with 0xe0413103. 114 altered cases rejected. The X23 hosted simulation detected 19 mutations. Its fixture now models thread-local state and excludes unrelated DLL dispatch. PE32 covers one outstanding top-level filter per thread. No full structured unwinding claim.

[Original helpers](vendor/README.md) stopped at InterlockedExchange on lookup 75. Both jobs ended with code 2, neither product registered. Another 30 altered records rejected. Replay with python -B filters/verify.py and python -B vendor/verify.py.
