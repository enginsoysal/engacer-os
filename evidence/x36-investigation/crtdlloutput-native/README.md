# X36.11 — original Firefox MSI still fails after CRT loading advances

Development boot 43dc9065712851e9de84034334b3bdf6 built from 09c33e7394cd876d1c28325e0cc62541ac5c8876 with extra loader diagnostics. The QEMU disk is an expanded 4 GiB test clone. No ISO release. Run python msi/verify.py and python cold/verify.py.

A Files double-click on the unmodified Firefox Setup 160.0.1 MSI reached review, staging and launch. The embedded installer matched its reference bytes. Host observations of successive guest disk generations matched 76 unpacked entries and 75 provisional product files by length and SHA-256. These observations do not prove a committed installation.

Neither child reported the earlier set of 20 missing imports. The first now reports 20 imports from default-browser-agent.exe. The second reached mozglue.dll and reported 24 missing imports before the diagnostic cutoff. Together they report at least 40 distinct unresolved pairs. The 26 additional distinct on-call refusal pairs are load-time warnings, not evidence of calls. Both AMD64 processes returned 1. The setup helper returned 0 and the installation job failed. A separate live inspection also observed an error creating Firefox.lnk. It is not counted as a proven root cause.

Independent cold boot of a clone confirmed no registered app and no intact product payload. 94 data files remain (51,344 bytes). Cleanup remains open. No 1117 observed. Sixteen installation controls and fourteen cold-boot controls rejected altered observations.
