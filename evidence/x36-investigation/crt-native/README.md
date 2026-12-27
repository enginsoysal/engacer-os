# Native i386 heap · partial X36 result

Production commit b4bcdf36bdb29521040f1c2d6be52560ba9704bd. See [independent QEMU evidence](qemu/README.md). Two development disks, no ISO. Run python -B qemu/verify.py here. The test application uses static imports and separate caller-cleanup assembly. Positive and deliberately damaged executables were built from the same probe. No external runtime supplied these two C functions.

Engacer implements malloc and free for static MSVCRT.dll imports on i386. Per-process kernel metadata tracks small slots in shared pages and larger dedicated regions. The last free returns the backing allocation. The Windows worker serializes calls. Heap requests remain constrained by the existing arena and mapping limits. This is not a full C runtime. No dynamic CRT module, errno contract, additional CRT functions or general MSI support is claimed.

From source 1ae03c3a run these on Windows with Python, clang and lld-link.

    python -B tests/m14/x22_host.py
    python -B tests/m14/x25_host.py
    python -B tests/m14/x26_host.py fasmw17335.zip
    python -B tests/m14/x28_host.py
    python -B tests/m14/x36_crt_imports.py FIREFOX_STREAM THUNDERBIRD_STREAM

16 + 18 + 23 + 26 detected host mutations across allocation, DLL, PE startup and pipe tests. Only some mutations concern the new heap. Static inventory read both original Binary.WrappedExe streams with the digests in imports.log. All five named static imports resolve for each file. The inventory simulates ASCII comparisons and does not execute the files. Mixed memory permissions and delayed imports still block the original installers. No original Firefox run, restart, application compatibility or release acceptance follows from this result.
