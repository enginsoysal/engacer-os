# X36.11 — native C locale character operations and stream reopening

Independent AMD64 QEMU boots on bbd3139811f987eb32432d0a23456a07ed4042f7 and a43b2b9e3c68cd6e72f5d5662c30291aa05479cc. No ISO. No 1117 observed.

Run python rejected/rejected.py for the failed original comparison. An implicit host locale led to excess lowercase mappings. The first independent C locale sweep found 247 differing units and five comparison signs. The first verifier had local variable shadowing corrected before replay. The recorded data was retained. Run python text/verify.py for the same package on the corrected build. 327 fields and all 65536 UTF-16 code units compared successfully with the Windows C locale. 333 mutations rejected. This does not claim support for other locales.

Run python files/verify.py for a separate file test with actual stream reopening, file handles, line reads, failure cases and two files checked on disk. 133 mutations rejected.
