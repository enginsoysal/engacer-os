# X36.11 · Process affinity

Source 7ac9b100cdfe3eb42d5fce45a1c271f0039d1247, build eff50a8a79bbcca155a5acd9497cee03. Four development boots. No observed 1117. No ISO.

[QEMU and caller observations](workers/README.md) include 32 calls, new threads, APIC IDs and actual CPU traces. QEMU exposes two virtual CPUs. The Windows scheduler uses one execution context. Both masks describe this context. No claim of multi-worker support. The before/after CPU samples cannot prove uninterrupted residence. The test rejected 202 altered observations. tests/m14/x36_affinity.py used controlled scheduler state, simulated runnable threads and output buffers. It rejected six mutations including constant output. X27 host regression passed.

[Original helpers](vendor/README.md) reached 56 lookups. Both stopped at GetSystemInfo with job code 2 and no registration. Another 30 altered records rejected. Replay here with python -B workers/verify.py and python -B vendor/verify.py.
