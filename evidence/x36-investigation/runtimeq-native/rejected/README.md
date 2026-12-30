# AMD64 module enumeration and interrupt clocks

Run python -B verify.py to replay the checks. One disposable QEMU guest booted an installed development disk, without an ISO. The MSI holds the standalone probe and a separate PE DLL returning two runtime-dependent values. Tests interact only with the calling guest process. The report is written under Documents and includes the actual handles and clock samples. No Firefox compatibility or cross-process support claim.

The PE imports are recorded in vri64/*.txt. The probe checks the required byte count, a zero-capacity query, one-handle and full snapshots, incomplete trailing bytes, untouched sentinels, dynamic load, two calls to the DLL export, unload and absence, a null handle, an unsupported process handle and invalid output parameters. The module list checks mapped images, not virtual built-in providers. Two randomized waits are compared to GetTickCount and performance-counter samples. These counters share the guest's timer hardware so they do not establish precision relative to external physical hardware. Sequential calls also check sub-millisecond samples and monotonic progression. Mutated data are rehashed before verification to distinguish behavioral checks from simple integrity checks.

## Rejected first attempt

Run rejected.py to check the rejection. The synthetic DLL had a fixed base outside the supported image range and no relocations. The probe stopped with exit 1, with no report. The verification plan above could not complete on this input. This is a separate limitation. The repeat uses a relocatable DLL at the same preferred base, preserving the main executable and the challenge.
