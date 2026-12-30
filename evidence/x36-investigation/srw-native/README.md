# X36.11 — native reader and writer synchronization

QEMU development ESP cd656d1707730023e872c9774f07fc76, source 580678afaa0cf54ec41b1226ca060e6ce0c49d3f. Eleven AMD64 ntdll imports share synchronization state with Win32. Independent tests cover concurrent readers, exclusive ownership, failed attempts, wake and broadcast, timeouts and last error. Run python -B qa/verify.py to check the observation and 67 mutations.

The isolated Windows Apps start failed at NtQueryVirtualMemory in mozglue.dll. The actual call site and 35 original PE files were checked separately. Run python -B isolated/verify.py for this failure and 40 negative controls. No observed 1117. This is diagnostic evidence only.
