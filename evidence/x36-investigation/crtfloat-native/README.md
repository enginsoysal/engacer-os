# X36.11 — native AMD64 numerical contracts

Source e1210ff1c300fb7c0b1db1970fb40b7efd34eb29, initial development ESP 8c89ea7f6033cbdc8435b8a44e98d04294151c7f432cb4f71b104f60fbfea5c2.
Source 68d339f7949eef3cd8e8ca0d61b169963959fcaf, retested development ESP 5c62819f5197ff845af2d7586caa0f88dcc0fe4d6813ed72e8915f9daac2876b.

Two independent QEMU boots with the same test MSI. Execute python -B rejected/rejected.py for the failed observation, then python -B qa/verify.py. The first run failed on two invalid-result signs and four powf error numbers. After correction all 300 recorded values matched Windows exactly, including all six prior differences. 303 mutations rejected on retest, no 1117 observed. These tests cover the measured inputs only.

On the Windows build host run python tests/m14/crtpower36.py. The 5,121 sampled double pow results differed by at most one unit in the last place. The host test treats NaNs as equivalent and does not check errno. The independent guest comparison checks both. Engacer uses native x86 floating point instructions and bit fields for these operations. No runtime library added.

inventory/verify.py compares direct-import counts with the static table classification. MSVCP140.dll has 185 direct entries, 28 absent names, 8 explicit refusals on this development build. Name presence does not establish a working import. This is not a release or browser qualification.
