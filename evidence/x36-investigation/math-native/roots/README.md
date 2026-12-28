# CRT square root and user math error callback

Each of two installed QEMU development guests runs a freestanding PE twice. The caller dynamically resolves msvcrt.dll sqrt, _errno and __setusermatherr. Cases include a random perfect square, eight challenge-derived arguments, sqrt(2), negative zero and negative arguments before registration, with an accepting or refusing callback, after replacement and after removal. The callback captures _exception metadata and raw binary64 arguments before changing the return value. The verifier checks the actual bytes on V6 against Python math.sqrt, exact custom results, NaN classification and the caller's errno slot.

Run python -B verify.py for replay. For a fresh run use Windows Python 3.12 with msilib and the project build dependencies. Rebuild with fixtures.py and rebuild.py for mth32 and mth64. watch.py expects ../math36build.log, ../dev36, the donor snapshot and repository tools. There is no ISO. The donor disk and full CPU logs are excluded.
