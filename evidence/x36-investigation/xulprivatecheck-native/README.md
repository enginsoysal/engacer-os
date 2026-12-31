# X36.11 — browser BL

Independent QEMU development boot 9058248553d03129c942af5f7fa372ce on 550fae6be5cb486d07c35de15b1d88d54f25e278. Only XUL ADVAPI32 slots 8 and 23 changed since BK. 21 deferred XUL slots remain, 73 across six modules. The original process exits 1 at GetProductInfo. 52 corruptions rejected and no 1117 observed. Replay with python -B qa/verify.py. This isolated diagnostic does not establish a successful installation.
