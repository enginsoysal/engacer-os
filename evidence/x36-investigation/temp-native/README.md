# X36.11 · Temporary paths

Source 03802fb7228a988d63283e711766956538a21f4e, build 6b4bfbf67707bb5043bd1f264fcb726f. No ISO. No observed 1117 in four development boots.

[QEMU and disk observations](temporary/README.md) measured required sizes, terminators, invalid buffers, file creation and cross reads on x86 and x64. Both files were located under the application and user-specific directory. The x64 A function now checks the output and uses the actual conversion result. 154 altered records rejected. X26 and X32 simulated tests passed after correcting a stale dispatch selector and the host invocation.

[Original MSI helpers](vendor/README.md) reached 40 lookups. Both stopped at FindClose with job code 2 and no registration. Another 30 altered records rejected. Replay here with python -B temporary/verify.py and python -B vendor/verify.py.
