# X36.11 · CRT application type and runtime errors

Source 7bf6486b31b50db58b4f476894e24cfa9fa9423f, development ESP 1045bddf40d1824c39814b22c4b11340. Three QEMU development boots, no observed 1117. No ISO.

[Guest observations](type/README.md) include redirected stderr, actual status 255 and modal interaction on both ABIs. The original AMD64 [rendering failure](../atype-rejected/README.md) was corrected in the static control. Compare [i386](type/atl64/close32.png) and [AMD64](type/atl64/ok64.png). The i386 fatal window supports dismissal through Close. This is not a general i386 MessageBox implementation. 381 altered records and one incorrect topology rejected.

Both [original helpers](vendor/README.md) reached 103 requests and stopped at msvcrt.dll!_controlfp. Neither installed. 30 altered records rejected. Replay with python -B type/verify.py and python -B vendor/verify.py. Visual review is separate.
