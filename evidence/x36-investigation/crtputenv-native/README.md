# X36.11 — native runtime environment updates

Independent AMD64 QEMU development boot 3458761ab5582679ccb1c2ab446720f9 on ff791bd15bdd37e2eae07cf0a553c0d1705f6d0d. Run python qa/verify.py. Four read paths (CRT and Win32, narrow and wide), Unicode values, 80 updates, removal and both initial snapshots were checked. 131 mutations rejected. No 1117 observed. No ISO release.

This covers the measured process environment, not all code pages, concurrent readers or unlimited block sizes.
