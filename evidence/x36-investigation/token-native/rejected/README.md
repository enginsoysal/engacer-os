# Failed baseline

**x64 failed acceptance.** Replay the exact defect with python verify.py. Run python acceptance.py to reproduce the test failure. Index 77 and 91 of both x64 reports contain 0 for CloseHandle. Index 92 and 96 contain 1 for subsequent successful read and disable-all, confirming continued usability of a token with no assigned privileges. The x86 reports show successful close and error 6 on subsequent operations. The two scripts use the identical snapshots.
 
# Unprivileged process profile

QEMU installed guest with development ESP. Two fresh callers per architecture, each resolving APIs dynamically and checking an ordinary process with zero assigned privileges before and after denied or unassigned requests. Tests include user identity, primary token, exact sizes, invalid process, access and stale handles. The host only calls LookupPrivilegeValueW to confirm name-to-LUID mapping, never to change permissions. Run python verify.py without -O. CPU tracing samples caller entry only.
