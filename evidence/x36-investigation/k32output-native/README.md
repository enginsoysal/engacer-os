# X36.11 — original MSI on the kernel32 PE build, failed

Development build 95f916a600d94415de37db2e0e3d6ef00c705c8a, boot 29e5257a5902561b7b96c7852b1084f4. This run predates the WSOCK32 PE library and the later CRT changes. Native QEMU development boot on an expanded test volume. No release ISO.

Run python -B msi/verify.py. Across successive storage snapshots, 76 archive files and 75 provisional product files matched the independent lengths and SHA-256 values. The two browser launches reached nss3 and each hit the diagnostic cutoff at 24 unresolved WSOCK32 imports. There were also 168 on-call warnings (68 distinct), two unavailable user32 DPI queries and 43 i386 bind errors across six symbols. The wrapper returned zero but two AMD64 children exited 1, another returned 0x8000ffff and the overall job failed. The MSI replay rejects 16 mutations plus five archive controls.

Run python -B cold/verify.py for the independent cold start on a clone of the stopped disk. No registered app or installed product files. 94 data files remain. The reviewer strengthened the on-call check after one altered warning escaped a count-only comparison. Fourteen invalid observations rejected. No observed 1117. Installation, cleanup and launch are not accepted.
