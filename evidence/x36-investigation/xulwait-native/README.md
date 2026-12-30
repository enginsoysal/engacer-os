# X36.11 — process-local address waits

Independent AMD64 QEMU probe on f6534bbc13ad858ed59b9432127df9559f0bb99d, boot 57351e6636a850bd62bc2653fe2f230a. Three threads wait on A and one on B. One wake, a broadcast and an independent wake produced distinct observations. Tested all four widths, invalid inputs and a 120 ms timeout (130 ms observed). 131 mutations rejected. No observed 1117. This does not test forced thread termination. Replay with python -B qa/verify.py.
