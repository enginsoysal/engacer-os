# X36.11 · Pure virtual dispatch

Source 66491d635325c0e9400eb387c5d919e97db86f2c, development ESP f7937e06d6f97b5bf9d1e1f03727d541. Three QEMU development boots, no observed 1117. No ISO.

[Guest observations](pure/README.md) include a direct call and a compiler-generated virtual dispatch on both ABIs. The Engacer CRT reports R6025 via stderr and terminates with 255. This is a deliberate difference from the local legacy system library, which raises STATUS_NOT_IMPLEMENTED. The handler accessors are absent. 381 altered records and one incorrect topology rejected. The X26 simulated regression rejected 23 mutations.

Both [original helpers](vendor/README.md) made 107 GetProcAddress requests and reached VirtualProtect. Both subsequently faulted at address 0x40020f and terminated with 0xc0000005. Neither installed. Reaching the next operation does not prove execution of all resolved functions. Replay with python -B pure/verify.py and python -B vendor/verify.py.
