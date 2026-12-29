# Independent SHGetFileInfoW checks

One development boot per architecture. The two private MSI callers run twice and query a real file and directory with display-name and type-name flags. They then simulate file and directory attributes on a nonexistent name containing a Latin accented character and eight hex digits derived from the archived challenge. The verifier checks exact UTF-16 values including terminators and guard words around each native output buffer. Simulated paths must stay absent on disk.

Missing real paths, undersized output and unsupported PIDL flags are negative cases. The x86 caller also requests an unsupported icon. This does not cover AMD64 icons or other shell operations. CPU entry samples, guest reports, V6 storage records, kernel serial output and intentional corruptions are checked separately.

Replay the observations with python -B verify.py. Regenerating fixtures requires 64-bit Windows Python 3.12, LLVM and the repository build dependencies. Run fixtures.py inf32 and fixtures.py inf64 in a separate copy with challenge.bin retained. MSI IDs vary. rebuild.py with the same arguments checks the archived executable hashes. sdk.c checks layouts against Windows SDK headers with Clang targeting i686-pc-windows-msvc and x86_64-pc-windows-msvc using -fsyntax-only. No release ISO is covered.
