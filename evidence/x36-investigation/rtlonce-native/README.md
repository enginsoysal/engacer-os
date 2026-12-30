# X36.11 — one-time initialization on AMD64

QEMU development ESP fb8061d0aa2b806095a435f330547381, source 134bc6750918aa9c9a97ff79b20ca54f10bee36f. The independent program used RtlRunOnceInitialize and RtlRunOnceExecuteOnce with a failing callback, retry, a second thread and a null context pointer. Run python -B qa/verify.py to check observations and 51 mutations.

An isolated launch verified the 35 original PE files and failed at a call to RtlAcquireSRWLockExclusive. Run python -B isolated/verify.py for this failure and its 40 mutations. No storage error 1117 was observed. This launch used a separate diagnostic disk. It did not repeat the original installer.
