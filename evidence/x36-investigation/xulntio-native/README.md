# X36.11 — native file transfers

Development boot 589065ab3fb52d67d2444dc53e97574b. QEMU V6 disk independently read after guest writes, patch and append. All 12,608 bytes matched. Independent handles, sharing errors, status blocks, offsets, short read, EOF and event checks. Inline regular file transfers only. APC routines, custom context and keys unsupported. 516 mutations rejected, no 1117 observed. Replay python -B qa/verify.py.
