# X36.11 — native copy progress and cancellation

Independent AMD64 QEMU boot 2584e54ff21d4c34f3d3ebc0be2e7d9e on 7c0adcbccdd3f4f1baf985f47d2232c975a5c9b3. Seven copy scenarios with 153,827 source bytes, separate destination checks on V6, progress, stop, quiet, cancellation and existing file protection. The independent verifier initially raised IndexError. See precheck.py and the corrected replay of the same captured bytes. 523 mutations rejected. No observed 1117. Only flags zero and FAIL_IF_EXISTS supported. Replay with python -B qa/verify.py.
