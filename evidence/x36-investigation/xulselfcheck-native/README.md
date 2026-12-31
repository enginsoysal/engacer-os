# X36.11 — browser BO

Independent QEMU development boot aeba0f70b6bce482d4050d37d462c496. Only XUL slots 293 and 295 and Firefox slot 125 changed since BN. 16 deferred XUL slots remain, 67 across six modules. The original process exits 1 at GetProductInfo. 52 corruptions rejected and no 1117 observed. Replay with python -B qa/verify.py. Self-process operations only. This isolated diagnostic does not establish a successful installation.
