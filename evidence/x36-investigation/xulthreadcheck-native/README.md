# X36.11 — browser BM

Independent QEMU development boot 211bb09cf94a96895849898d034d5a4d. Only XUL slots 201 and 274 changed since BL. 19 deferred XUL slots remain, 71 across six modules. The original process exits 1 at GetProductInfo. 52 corruptions rejected and no 1117 observed. Replay with python -B qa/verify.py. This isolated diagnostic does not establish a successful installation.
