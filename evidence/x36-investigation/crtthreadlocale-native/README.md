# X36.11 — native thread-local C locale

Independent AMD64 QEMU boot 80c56057eb039ea41fd4ba43375780f0 on 0d35c852083c45bec9e3cfb09988e9c332e9308f. Run python qa/verify.py. Three different thread IDs, private C data, shared mode and 257 classification values. 67 mutations rejected. No 1117 observed.

Only the C locale and ordinary mode requests 0, 1 and 2 are supported. Unlike the Windows startup-specific request -1, Engacer rejects that mode with EINVAL. No claim about thread slot reuse, installation or release.
