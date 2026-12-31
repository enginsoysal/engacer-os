# X36.11 — current process cycle time

Independent QEMU development boot cb0846fe10d86586c970d68fcd87f772, commit de37619db112f4baf071f8c41384d61cd1554c0d. Native scheduler accumulates dispatched cycles at process scope. The AMD64 probe ran two different computations in two threads, checked six increasing samples including worker exit and handle closure, and confirmed invalid handle refusal. This does not measure frequency accuracy or SMP behavior.

Replay with python -B qa/verify.py. 515 mutations rejected. No marker for 1117.
