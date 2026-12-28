# Unprivileged process profile

QEMU installed guest with development ESP. Two fresh callers per architecture, each resolving APIs dynamically and checking an ordinary process with zero assigned privileges before and after denied or unassigned requests. Tests include user identity, primary token, exact sizes, invalid process, access and stale handles. The host only calls LookupPrivilegeValueW to confirm name-to-LUID mapping, never to change permissions. Run python verify.py without -O. CPU tracing samples caller entry only.

Pass the directory of the rejected evidence to python compare.py to check identical test PE, MSI, probe source, random challenge and differences in returned 32-bit words. The comparison ignores process ID only.
