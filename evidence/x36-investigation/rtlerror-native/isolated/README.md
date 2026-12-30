# Isolated launch after adding native error and timing APIs

The stopped private QA disk was cloned and paired with the new development ESP and matching runtime. The 35 original PE files were checked before and after the Windows Apps launch. The sampled CPU entry was 0x11003b9c0 at CPL3. The application stopped with an access violation 0xc0000005.

The page fault at RIP 0x110186587 names virtual address 0x701e0000. In user/windows8/providers145.inc, ntdll.dll is provider 30. The module formula in user/windows8/api.c returns exactly 0x701e0000 for that provider. Using the recorded mapping order and the normal Engacer allocation spacing gives a calculated base of 0x110120000 for mozglue.dll. The original code at offset 0x66587 compares a 16-bit memory value with the MZ signature. This supports an attempted read of an NTDLL image header. The base is inferred from loader layout, not a sampled register. The separate failed lookups do not identify the faulting operation.

Run python -B verify.py for replay. To independently check original PE metadata and the signature comparison, run layout.py and sitecheck.py each with the original MSI and 7-Zip as arguments. sitecheck.py additionally accepts the matching source checkout as its third argument to check the provider name. No binaries are distributed. No vendor installation was attempted in this diagnostic.
