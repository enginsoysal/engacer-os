# Isolated launch after adding five NTDLL memory exports

The private QA disk from the earlier isolated diagnostic was cloned while stopped. Its full hash was checked before replacing only the development ESP, its paired fixture installation records and pinned runtime. The pre-existing QA package was retained. No vendor MSI or vendor custom action was run in this iteration. All 35 PE files matched the original extracted hashes before and after the Windows Apps launch. The CPU sample at 0x11003b9c0 confirms AMD64 guest CPL3 execution.

The process progressed past the prior call site, then ended with an unhandled delay-load exception 0xc06d007f. The original delay-load report identifies ADVAPI32.dll RegGetValueW with error 127. The earlier GetProcessMitigationPolicy dynamic lookup still failed. The 78 deferred-import warnings are not evidence of 78 attempted calls. This is a failed startup, with no browser or installation success claim.

Run `python -B verify.py` from this folder. To rerun in QEMU use the same private stopped source retained by QA-isofire-36, the repeat.py procedure documented there, and the development files pinned by native.json. No supplier payload or disk image is published.
