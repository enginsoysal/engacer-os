# X36.11 · Default file stream enumeration

Source 2bff7233e8c6270460f5375f3f920fc21b4695fa, development ESP 0e76574659751d036750ce973bb85ff1. Four QEMU development boots, no observed 1117. No ISO. Only prior header evidence was added during testing.

[Guest observations](streams/README.md) include files with 0, 128 and 4224 bytes, exact ::$DATA sizes, cross-use of tokens, closure, EOF and invalid arguments. This covers the single unnamed V6 data stream. 192 changed records and two incorrect topologies rejected. The X26 simulated regression rejected 23 mutations.

Both [original helpers](vendor/README.md) reached 111 requests. SetDefaultDllDirectories and SetDllDirectoryW did not resolve. The final LoadLibraryA request for USER32.dll failed with 5, followed by 0xc06d007e. Neither installed. Replay with python -B streams/verify.py and python -B vendor/verify.py.
