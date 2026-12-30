# X36.11 — browser AA

Independent isolated QEMU boot 69ca91be812810f04942a52ec8a6859a, build e4bd5a903c406d51a68a3226f4fc93d7db0bb921. Only descriptor 3 slots 154, 159 and 162 in XUL changed since Z. No missing XUL imports, 96 still deferred and 166 deferred across six modules. The original process exits 1 at GetProductInfo. 52 corruptions rejected, no 1117 observed. Replay with python -B qa/verify.py.
