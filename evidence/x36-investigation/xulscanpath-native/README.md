# X36.11 — native UTF-16 scanning and Windows path canonicalization

Initial development build 252c6aa603138d32ad55c0adeb0df96ce72aaf7f, boot d36e3b9061f6744ae50b8ffc1202699c. Replay with python -B rejected/rejected.py and python -B rejected/semantics.py. Four return values disagreed with the reference. Eleven additional buffers differed only after their terminator. All path guards were intact.

Corrected build de5857858be7f292cd3c4754bba510863653928a, boot bc3e8bc42eaf64a932f55647ef00a5fb. The same probe MSI produced identical results in 76 scans and 37 paths, including all 96 output bytes per case. The shared byte scanner also passed its 67 regression cases. Run python -B qa/verify.py and python -B regression/verify.py. 546 mutations rejected on the repeat. No marker for 1117. This does not establish application startup.
