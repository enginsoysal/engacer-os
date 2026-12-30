# X36.11 — independent isolated AMD64 launch after the file, time and stream changes

Development build 6d9b01d5c19e427e3c9acfd5539ea3e56ca2cecd, boot 7c1ab431bdec20b1f29d3a29597a450a. Launch failed with exit code 1. Replay with python -B qa/verify.py. Compared with Q, the 25 newly resolved ordinary XUL imports correspond to ten file and environment entries, eight clock entries and seven stream entries. Of 1793 ordinary XUL slots, 26 remain missing and 120 unavailable on call. Six modules emitted 226 rejection records. No behavioral inference for the other slots.

This is an isolated diagnostic with 35 original PE files, not a complete MSI run. 49 mutations rejected. No marker for 1117. X36 remains open.
