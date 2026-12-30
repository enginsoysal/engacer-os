# X36.11 — native environment inheritance and bounded wide copies

Independent AMD64 QEMU boots. First run on cedbe394cb0e15c56e57d6415b8d60543691e918. Repeat and child run on 221d433db211265d25dff6cb21acab162c4431eb. No 1117 observed. No release image.

Run python rejected/rejected.py for the failed original 83-variable case. The CRT table was dynamic but both the native environment and kernel child validation still enforced a separate 64-entry maximum. With eight existing entries the first probe could add only 56. The previous regression tests/m14/environment143_native.c required the old limit. Its entry-count assertion now requires 83 additional entries. The independent evidence below uses separate probes.

Run python repeat/verify.py for the identical MSI after removing the count limits. All 83 variables and 20 Windows wcsncpy_s cases verified. Run python child/verify.py for CreateProcessW from PID 10 to 11, inherited data checked by both Win32 and the CRT, and mutation in the child without affecting the parent or original snapshot. Each retest rejected 387 mutated observations.

Environment block byte limits, individual name and value length limits, and outstanding environment-copy limits remain. The CRT name comparison here covers C locale ASCII case folding.
