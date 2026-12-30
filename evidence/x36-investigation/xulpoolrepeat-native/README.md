# X36.11 — native wait regression

Independent AMD64 QEMU boot 7e122032ac1dab0997125fd84e1d1d68. Repeated the prior wait and simple callback MSI on the registered wait implementation. The measured timeout was 200 ms. 259 mutations rejected, no 1117 observed. Replay with python -B qa/verify.py.
