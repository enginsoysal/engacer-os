# X36.11 — CRT descriptors and streams

Development build 90f47a10c6165e1474604d767716fb73c71e206f, boot 303e9f7a4d6586c91f982ec24f48e7cd. Run python -B qa/verify.py. Independent AMD64 QEMU probe, 31 Windows reference outputs, a separate check of 128 bytes on native storage, 132 rejected mutations. No observed 1117. Includes the _fdopen import through the math contract and file position, EOF and error checks. This covers the tested binary modes, not all CRT flags or browser installation.
