# Writable CRT command-line globals

Two installed development QEMU guests. Each parent runs twice, starting a same-width and a cross-width child each time. The command includes the quoted full executable path, a quoted two-word string, a challenge-dependent token and a unique index. The verifier derives all four string buffers independently for each PID and compares the complete little-endian bytes on V6. Both globals must be writable and stable on repeated lookup. Child writes must leave the parent pointers unchanged. This test covers ASCII command-line data represented by both API widths.

Use python -B verify.py for replay. To regenerate probes use fixtures.py and rebuild.py with cmd32 and cmd64 under Windows Python 3.12 with msilib and the repository build dependencies. watch.py expects ../cmd36build.log, ../dev36, the donor snapshot and repository tools. There is no ISO. The donor disk and full CPU logs are excluded.
