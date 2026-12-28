# Private i386 allocation arena

Two processes on a single installed development guest request 32 MiB plus 128 bytes, 40 MiB, and 65 MiB each via both malloc and VirtualAlloc. The probe writes a challenge-derived word to every page and the final byte, reads the words back in reverse order and verifies a rolling checksum independently on replay. Each release must restore the previous virtual budget reported by GlobalMemoryStatusEx.

An initial request over 128 MiB must fail via both APIs. A further 65 MiB request while a 65 MiB block is live must also fail without changing its contents. These cases measure the shared 128 MiB i386 address arena, not the x64 runtime, the maximum supported file size, or physical reclamation.

Run python -B verify.py for replay against V6 snapshots, CPU entry samples and negative controls. Rebuild with fixtures.py and rebuild.py for arq32 using Windows Python 3.12 with msilib and the repository build dependencies. watch.py expects ../arena36build.log, ../dev36, the donor snapshot and repository tools. There is no ISO. The donor disk and full CPU logs are excluded.
