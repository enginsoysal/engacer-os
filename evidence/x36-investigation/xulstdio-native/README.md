# X36.11 — native CRT stream state, temporary names and output

Development build 6d9b01d5c19e427e3c9acfd5539ea3e56ca2cecd, boot 7c1ab431bdec20b1f29d3a29597a450a. Replay with python -B qa/verify.py. Independent AMD64 QEMU checks of ferror, rewind, _isatty, putchar, puts, _mktemp_s and _wmktemp_s. The parent recorded actual bytes sent by a child with redirected stdout. Tested collisions, disk contents, EOF and error recovery. All 71 mutations rejected. No marker for 1117. This probe does not establish browser compatibility.
