# Isolated launch after adding the native NTDLL image

The stopped private QA disk was cloned and paired with the new development ESP and matching runtime. The 35 original PE files were checked before and after the Windows Apps launch. The sampled CPU entry was 0x11003b9c0 at CPL3. The worker mapped the new 16384-byte NTDLL image after mozglue.dll. The prior page fault was absent.

Firefox exited 1. Its unsupported call returned to address 0x11013cde9. With the recorded mapping order, the calculated base of mozglue.dll is 0x110120000. This puts the return at RVA 0x1cde9. The original code at 0x1cde3 calls the IAT entry at 0xb7800 for OpenProcessToken in api-ms-win-core-processthreads-l1-1-0.dll. The recorded arguments specify the current process and access mask 8. This identifies the unresolved call. The test did not inspect any token. Confirm the static attribution using sitecheck.py ORIGINAL_MSI PATH_TO_7Z. The GetProcessMitigationPolicy and SetProcessDpiAwarenessContext lookups failed separately.

Run python -B verify.py to replay the recorded failure with negative controls. The disk preparation procedure remains that of the initial isolated diagnostic. This was an isolated execution check without vendor custom actions.
