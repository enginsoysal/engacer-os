# X36.11 · Atomic LONG operations

Source 593073017e39b8e584fa515dd6be571e74add991, development ESP af730b5d1f9b949c23446ae028fa5317. Four boots. No observed 1117. No ISO.

[Guest observations](threads/README.md) confirmed five dynamically resolved operations on aligned 32-bit words. Each of four processes used two threads with 512 individually observed prior counter values. Includes overflow, failed and successful comparisons and adjacent words. This tests interleaving on the current scheduler. No multicore contention claim. 1,858 altered records or topologies rejected. The hosted arithmetic test separately detected seven compiled mutations.

[Original helpers](vendor/README.md) stopped at GetStartupInfoA on lookup 77. Both jobs ended with code 2, neither product registered. Another 30 altered records rejected. Replay with python -B threads/verify.py and python -B vendor/verify.py.
