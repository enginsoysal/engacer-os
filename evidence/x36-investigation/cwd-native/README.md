# X36.11 · Process directory

Source 235e9f9b04b6ff0e70367acfd926b7970a479d69, build c156f0b0028fb17e2dd8ad7760d61487. Four development boots. No observed 1117. No ISO.

[Process and disk observations](directories/README.md) include 96 directory reads and 24 switch attempts. Relative paths in both encodings created the expected bytes and names. Invalid input and a file target left the directory unchanged. Each new process started in Documents. 296 altered measurements rejected.

Host simulations x27_host, x29_host and x32_host passed. The first run exposed obsolete host assumptions about the process structure, pipe tag, dispatch range and inheritance. X27 now checks forwarding the inheritance flag as well as rejection of unsupported creation flags. X32 compiles the dispatch validation and TempPath branch in isolation. Unrelated calls abort. Its negative variant now explicitly returns unsupported instead of falling through.

[Original helpers](vendor/README.md) reached 36 lookups and stopped at GetTempPathA, job code 2, no registration. Another 30 altered records rejected. Replay here with python -B directories/verify.py and python -B vendor/verify.py.
