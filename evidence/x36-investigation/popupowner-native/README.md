# X36.11 · Last active popup and immediate owner reactivation

The desktop now records the most recently active owned window on confirmed foreground changes. Both API paths consult the same kernel state. Returning to the owner clears its selection. A lookup checks the full window generation and ownership. [Win32 reference](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getlastactivepopup).

## Rejected build

[Independent rejection](rejected-A/results) on 69d9a10f3d9b09a04d6555ce4c6d0e955266766c, trimmed development ESP a18fe70906a1ff2596a042fbecfc3b01e68f940ffdabce3a745e4522a05d0a71. All four callers recorded 0 in fields 47 and 48. Immediately after the active popup disappeared, the old desktop slot still referred to its retired handle. The process comparison failed. Replay rejected.py in the results directory. A separate attempted Thunderbird disk copy failed the host integrity check before boot and is excluded from all guest counts.

## Retest

Source a8d0e82c0eefe1e086578367c4b915d1e3790a7b, trimmed development ESP 6ae92deeab0cb532c0291c71eb57bf14564d1ce73e89124e01fd10429b3546db. During that gap the desktop allows the same process to refocus the exact owner recorded for the retired popup. The immediate request in field 47 still runs without an inserted delay. Observation intervals and explicit painting changed to distinguish actual foreground from stacking order. An owned popup can remain above a focused owner.

[Independent retest](focus) confirmed the foreground sequence on the desktop and the pixel sequence in four processes. Stale handles produced 1400. The verifier rejected 126 altered reports per architecture and three pixel mutations per process. [Window identity regression](regression) passed. [Both original setup programs](vendor) still failed to load UAC.dll at UnhookWindowsHookEx (127). There are 11 unresolved static imports. Six retest boots, no observed 1117. This is not a complete installation or a final ISO test.
