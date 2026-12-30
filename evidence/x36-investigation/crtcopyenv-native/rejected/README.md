# Wide copy and narrow environment snapshot in AMD64 Engacer

A synthetic MSI runs in an isolated QEMU development guest. The caller creates 82 numbered environment entries with seeded suffixes plus a sibling with a longer name. It retrieves each by mixed-case name via getenv and checks absent names, a shorter prefix, invalid names and a null pointer. The Win32 environment subsequently changes one variable and removes another. The caller checks the live changes and verifies that the earlier CRT snapshot remains available.

The same caller executes 20 wide-copy cases. These cover normal and truncated copies, explicit counts, a zero count, zero and insufficient capacities, missing source and destination, embedded nulls and UTF-16 surrogate code units. Each result includes the return, errno and all 12 UTF-16 buffer units including guards.

Run python -B oracle.py on Windows AMD64 to reproduce the Windows UCRT wide-copy reference. The invalid parameter handler is limited to the oracle thread. Run python -B verify.py for replay. It requires the synthetic package identity, static imports, guest CPU and disk evidence, and 387 rejections including changed output fields, missing runtime metadata, missing CPU data and an injected 1117 storage error.

## Rejected

Only 56 numbered variables were accepted. Entries 56 to 81 and the longer sibling failed. The complete copy reference matched. Run python -B rejected.py for exact rejection and for mutation checks on all 384 report fields. This is a failure of the overall environment scenario. The missing entries never reached the CRT snapshot.
