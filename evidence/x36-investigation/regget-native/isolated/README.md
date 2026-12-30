# Isolated launch after adding RegGetValueW

The stopped private QA disk was cloned. The developer build was paired to this fixture, and all 35 original PE hashes were checked before and after the Windows Apps launch. No vendor custom action was run. CPU evidence confirms guest execution at 0x11003b9c0.

The prior delay import error was no longer reported. The new isolated process exited 1 with a missing Win32 API call at return address 0x110022b0e. The GetProcessMitigationPolicy lookup failed separately. Use sitecheck.py with the original MSI and 7-Zip as arguments to check the static path from RVA 0x22b09 through 0x22bb0 and 0x62050 to IAT entry 0x6fd08, ntdll.dll RtlRunOnceExecuteOnce. The 78 deferred warnings are not observations of calls. This is a startup failure.

Run python -B verify.py for replay. The private rerun method remains the same as for QA-isofire-36. No binary payloads are distributed.
