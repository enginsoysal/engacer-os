# Isolated launch after adding native reader-writer locks

The stopped private QA disk was cloned and paired with the new development ESP and matching runtime. The 35 original PE files were checked before and after the Windows Apps launch. The sampled CPU entry was 0x11003b9c0 at CPL3.

Firefox exited 1. Its unsupported call returned to address 0x11013467e. With the recorded mapping order, the calculated base of mozglue.dll is 0x110120000. This puts the return at RVA 0x1467e. The call at 0x14679 uses the thunk at 0xa0440 and IAT entry 0xb7a20 for ntdll.dll NtQueryVirtualMemory. The original process arguments show the current process, address 0x70010000 and information class 0. Confirm the static attribution using sitecheck.py ORIGINAL_MSI PATH_TO_7Z. The GetProcessMitigationPolicy lookup failed separately. No installer custom action ran in this test.

Run python -B verify.py to replay the recorded failure with negative controls. The disk preparation procedure remains that of the initial isolated diagnostic.
