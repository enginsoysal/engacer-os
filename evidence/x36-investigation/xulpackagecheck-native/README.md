# X36.11 — browser BB

Independent QEMU development boot 2a7c38bc3e7efc7a1f9c0309b5bde71a. Two XUL bindings changed since BA, plus one Firefox binding. 37 deferred XUL slots. 91 deferred across six modules. The original process exits 1 at GetProductInfo. 52 corruptions rejected, no 1117 observed. Replay with python -B qa/verify.py. This is a reduced fixture, not an installation.
