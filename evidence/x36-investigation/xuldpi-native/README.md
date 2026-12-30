# X36.11 — native monitor scale and logical DPI

Build de4a0c372c0ade6aedcb94134927ceddca030736, boot 7d5ab657649507b10839a8bf2eac5077. Independent guest measurements cover one monitor at 100%, comparing Win32 metrics with QMP dimensions, GDI and compositor settings. 87 fields, 101 rejected mutations. No marker for 1117. Replay python -B qa/verify.py.

The original verifier incorrectly expected untouched output on failure. The documented interface specifies a usable scale on failure. The original expectations and unchanged guest bytes remain available. On invalid handles the Windows host returned S_OK and 100, Engacer returned E_INVALIDARG and 100. This status difference is open. Physical and angular DPI are explicitly unsupported without panel measurements. No multi-monitor or alternative-scale claim.
