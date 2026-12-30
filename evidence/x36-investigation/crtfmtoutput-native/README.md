# X36.11 — two original AMD64 process faults after staging

**Rejected.** QEMU development ESP 3aa9ffca129ee67d2bcfe9b8cf090671, source f16eaee8e33161b07f0a275c9ce11145d3bb5d89. The original MSI and its wrapped EXE are identified by their hashes. The guest ran the installer from Downloads. Host sampling observed 76 exact extracted files, then all 75 core files in the provisional destination across catalog generations. The enlarged scratch disk is a test fixture.

The previous 18 static loader errors disappeared. The runtime still declared 75 distinct on-call refusal pairs and twice reported a missing QueryInterruptTime export. Declarations alone do not prove calls. Setup launched the agent and a second process. The agent also launched a child. Both Firefox processes faulted at 0x1101493ee (vector 13). Exit order was 12, 11, 13, 10. The zero from setup and the root did not override the failed job (0xc0000001).

The independent cold boot found no installed product, with 93 administrative records plus generation data remaining. No observed 1117. The inferred mozglue.dll offset 0x293ee is consistent with a breakpoint after a failed decommit. This interpretation needs a new original run. No ISO or browser support claim.

Run python -B msi/verify.py and python -B cold/verify.py for offline observation checks and mutation controls. Vendor payloads are excluded.
