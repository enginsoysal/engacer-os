# X36.11 — original MSI reaches execution of one AMD64 child, job still fails

Development boot 80c56057eb039ea41fd4ba43375780f0 built from 0d35c852083c45bec9e3cfb09988e9c332e9308f with loader diagnostics. The QEMU disk is an expanded 4 GiB test clone. No ISO release. Run python msi/verify.py and python cold/verify.py.

A Files double-click on the unmodified Firefox Setup 160.0.1 MSI reached review, staging and launch. The embedded installer matched its reference bytes. Successive guest disk generations matched 76 unpacked entries and 75 provisional product files by length and SHA-256.

The loader no longer reported the prior 40 distinct missing imports. PID 11 (default-browser-agent.exe) reached the execution message and exited 0x8000ffff. The specific cause within this child is unknown. PID 12 (firefox.exe) exited 1, reporting three unresolved imports from mozglue.dll without diagnostic cutoff: wcsncpy_s, _time64 and getenv. 35 on-call refusals (26 distinct) are not evidence of calls. The setup helper returned 0 and the overall job failed with the first child status.

Independent cold boot confirmed no registered product and no intact payload. 94 data files remain (51,344 bytes). Cleanup remains open. No 1117 observed. Sixteen installation controls and fourteen cold-boot controls rejected altered observations.
