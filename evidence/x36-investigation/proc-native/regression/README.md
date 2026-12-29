# Independent clipboard checks

Each guest launches two separate Windows processes. The first writes seeded text with an accent, CJK character and supplementary Unicode scalar through a movable CF_UNICODETEXT allocation. The second must read all three representations before emptying the clipboard or writing its own different value. Both callers read back after close and reopen. The verifier regenerates the exact UTF-16LE and UTF-8 bytes from the challenge and compares the guest results with independent QMP reads of the guest desktop clipboard length, payload and revision after each process exits.

The test covers format availability and enumeration, ownership changes, an unsuccessful free after transfer, rejection of closing while locked, stale handles, invalid windows, empty reads and calls on a closed clipboard. It checks text on Engacer's UTF-8 ACP and OEM profile. No host clipboard interaction, graphics formats or transfers between architectures are claimed.

Run verify.py without optimization. Use ENGACER_QA_BASE for the installed guest base when repeating developer boots. The supplier boundary and global memory regression are in separate evidence kits.
