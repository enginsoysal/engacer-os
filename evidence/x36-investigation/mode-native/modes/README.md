# CRT mode data on i386 and x86-64

Two installed development guests run two processes each. The freestanding probe checks _commode and _fmode as independent writable 32-bit words. Each process leaves both changed. The next process must see zeros again. The i386 probe tests both pointer accessors, aliasing and independent writes. The x64 probe must get 127 for each missing accessor.

The reference.cs observer reads the two data slots and checks accessor presence in the native Microsoft msvcrt.dll loaded in fresh .NET processes. For a local repeat compile with csc.exe /platform:x86 then /platform:x64, each in a fresh output executable, and compare the emitted JSON to x86.json and x64.json. The reference covers this local Windows environment only. The Microsoft DLLs are neither packaged nor used by the guest. The test does not claim that every stream mode or flush operation is implemented.

Run python -B verify.py for replay against V6 snapshots, CPU entry samples and negative controls. Rebuild with fixtures.py and rebuild.py for mde32 and mde64 using Windows Python 3.12 with msilib and the repository build dependencies. watch.py expects ../mode36build.log, ../dev36, the donor snapshot and repository tools. There is no ISO. The donor disk and full CPU logs are excluded.
