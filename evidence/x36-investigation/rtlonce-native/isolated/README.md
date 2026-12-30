# Isolated launch after adding one-time initialization

The same private QA disk with all 35 original PE files was cloned and paired with the new development ESP and runtime. All 35 files matched before and after the Windows Apps launch. The sampled CPU entry was 0x11003b9c0 at CPL3.

Firefox exited 1. Its unsupported call returned to address 0x1100309c9. The original executable's call at RVA 0x309c4 uses the thunk at 0x61f40 and IAT entry 0x6fc60 for ntdll.dll RtlAcquireSRWLockExclusive. Confirm this attribution using sitecheck.py ORIGINAL_MSI PATH_TO_7Z. The GetProcessMitigationPolicy lookup failed separately. No installer custom action ran in this test.

Run python -B verify.py to replay the recorded failure with negative controls. The disk preparation procedure remains that of the initial isolated diagnostic.
