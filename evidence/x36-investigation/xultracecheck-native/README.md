# X36.11 — browser BH

Independent QEMU development boot 664f44b399fbdfd99b8b51877cf18470. Only XUL ADVAPI32 slots 40, 70, 80 and 81 changed since BG. 28 deferred XUL slots remain, 81 across six modules. The original process exits 1 at GetProductInfo. 52 corruptions rejected and no 1117 observed. Replay with python -B qa/verify.py. This isolated diagnostic does not establish a successful installation.
