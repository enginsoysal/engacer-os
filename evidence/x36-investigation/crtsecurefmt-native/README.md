# X36.11 — native bounded byte formatting and UTF-16 streams

The first QEMU run (rejected/rejected.py) matched 43 of 44 Windows cases. For a wide string substitution on a text stream the guest stopped after X instead of writing X?Y. That failure is preserved.

The independent repeat on 988cdab17c8d10465521e4cc06df1adc22bf0aa9 (development ESP 232296e685e431862c161a5e22c50a5e) used the same test MSI and matched all 44 cases. The additional eight comparisons distinguish literal characters from substitutions, in binary and text modes with options 0 and 4. No storage error 1117 observed. Run python -B qa/verify.py and python -B omega/verify.py to check the captured observations and negative controls. These tests cover the exercised C locale cases only. Firefox installation remains open.
