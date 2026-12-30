# X36.11 — bounded narrow text input

Development build 71093211f58307e04bbf80c48ed9caf3694e6231, boot c0d6b7dadb89b3b1ad62cf72418188b7. The first test harness imported the scanner from the wrong DLL and was rejected before the test could execute. The corrected harness uses the stdio API contract.

Run python -B qa/verify.py. Independent QEMU comparison of 32 ordinary and 35 secure C-locale cases, including destination guards and insufficient capacity. 204 mutations rejected. No observed 1117. Explicit locale objects and non-C character encoding are not covered.
