# X36.11 · Rejected CRT data build

Source a3fc7ac30f8f8bb72fcbbf10ef1a2dd39ed13fdf, ESP 65a81e3ba953efb5c39699783b7599a6. **Rejected**. The [data probes](flag/README.md) passed, as did the simulated X26 host checks. Both [original MSI attempts](vendor/README.md) hit a kernel double fault before helper entry. No evidence of successful installation or further API progress. No observed 1117.

RIP 0x218e36 in block_irq is pushq %rbx. CR2 0xffff800000000ff8 is eight bytes below KERNEL_STACK in include/engine/process.h. The loader reserves 0xee8 bytes in the prologue at 0x302e7d. This points to stack exhaustion. Recheck after separating the command conversion buffer and FP scratch frame from storage operations.

Run python -B flag/verify.py and python -B vendor/verify.py. The second verifier reproduces the failure classification only.
