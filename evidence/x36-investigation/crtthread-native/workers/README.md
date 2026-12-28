# X36.11 CRT threads on PE32 and PE32+

Two separately compiled freestanding callers resolve _beginthreadex and _endthreadex via msvcrt.dll, then reject a missing name. Each MSI is installed on its own clean installed-disk clone. Two processes per guest write distinct reports. Run python verify.py from this directory. The test replays V6 bytes, recorded guest output, actual caller entry samples, guest exit status and deliberate corruptions. The CPU trace can repeat identical entry addresses. Process IDs, exits and the two files establish separate runs.

Two stdcall callbacks share a manual-reset gate. The parent checks zero-timeout waits and STILL_ACTIVE before releasing the gate. The IDs delivered by the CRT must match those observed inside the callbacks. Each callback reads a different 32-byte challenge and computes a distinct result modulo 2^32. One returns normally and the other calls _endthreadex. A marker after the latter call must stay untouched. Both exit statuses have the high bit set. After closing each thread a stale wait must fail with error 6.

Separate calls supply unsupported security attributes, a bad flag and an invalid ID destination. The verifier checks 50, 50 and 998 respectively, null returns and separate callback counters that must remain zero throughout both real workers and a further 40 ms of guest time. No suspended-start support is inferred.

Run summarize.py ../dev36 --save after a new local trial to prepare filtered CPU records. Full register state stays local. These are development ESP tests without a new ISO.
