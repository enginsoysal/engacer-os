# Independent x86 CRT adapter checks

From the repository root on Windows, with both commits available in Git and Python, Clang, LLD and llvm-dlltool on PATH, run python -B path/to/crt.py and python -B path/to/fixed.py. Both build synthetic freestanding i386 programs and one host observer in temporary directories. Source and guest hashes and seeds are in host.log and fixed.log.

The first run at b6bd80f1 found wrong refusals in 11 and 13. Narrow and UTF-16 copies start immediately after a short source including its terminator. The remaining destination must be zero-padded. Both returned status 87. At eefbff9f the same guests verified the bytes and exited with 51231 and 21623. Tests 15–16 place the destination on the terminator and 17–18 overlap from below. All four stopped with 87. Case 19 ends the destination immediately before the source and produced 19294.

Cases 1–2 exercise memory effects, realloc, overlapping memmove, unsigned comparisons, strings, truncation and padding. Cases 3–5 cover overlapping memcpy, double free, overflow and zero-length realloc. Cases 6–9 observe exit, abort, purecall and unsupported dispatch. Case 10 simulates failed allocation during realloc and checks the original data. Case 12 exercises unterminated input and case 14 an interior realloc pointer. For returning cdecl calls the observer checks that only the return address was popped. Eight temporary compiled mutations are recorded at the end of fixed.log.

Scope is the production interpreter and selected CRT dispatch plus bridge-crt36.inc on a host with host memory primitives. No ISO, QEMU, vendor application, complete Windows runtime or kernel integration was tested here.
