# Default file stream enumeration

An i386 and an x86-64 guest process enumerate the default stream of empty, 128 and 4224 byte files. Repeated from fresh processes. File sizes and bytes are checked against the guest volume snapshots. The 600-byte stream structure has an eight-byte length and 296 UTF-16 code units. The verifier checks the terminated name ::$DATA plus guards and handle independence. Negative cases include wrong search type in both directions, end of enumeration, stale handles, repeated close, level, flags, null output and a missing path. No alternate stream storage is claimed.

Run python -B verify.py for replay against V6 snapshots, CPU entry samples and negative controls. Rebuild with fixtures.py and rebuild.py for stm32 and stm64 using Windows Python 3.12 with msilib and the repository build dependencies. watch.py expects ../stream36build.log, ../dev36, the donor snapshot and repository tools. There is no ISO. The donor disk and full CPU logs are excluded.
