# Native AMD64 termination tables, argument vector and environment

One disposable QEMU guest boots the development disk without an ISO. The in-guest Windows installer registers an independently generated test MSI and executes its x64 program. This verifies a narrow CRT subset, not a complete Windows application.

The PE statically imports nine runtime and one environment contract names. Its report starts with callback order. Two separate tables contain 97 randomized and two distinct entries respectively. The two-entry table executes twice before the 97 entries, followed by a fresh cycle on the first table. Two process-wide registrations are drained using _cexit twice. A second drain must contribute no new callbacks. The verifier derives the complete 102-entry sequence independently from the recorded random bytes. It also checks return values and invalid operations.

The guest configures no arguments, then unexpanded narrow arguments. It compares the initial program argument with GetModuleFileNameA and records the actual text for independent verification against the installed package path. It checks refusal of an unsupported mode, pointer stability and errno. Both the initial and current environments must expose TEMP and USERPROFILE equal to real GetEnvironmentVariableA results, with a nonempty terminated initial array. This does not cover subsequent environment edits.

Run python -B verify.py for replay. It checks the input digest, guest-mode entry, execution and report from the guest filesystem. It mutates each of the 256 words separately while replacing the report hash in both snapshots, then tests missing runtime identity, a synthetic 1117 and missing user-mode CPU evidence. No supplier binaries are included.


The initial harness failed before boot due to missing duplicate header metadata. That input was restored from llvm-readobj output. The first path comparison incorrectly assumed the internal V6 storage path, preserved in checks-vfs.py. Fields 192–209 differed. The corrected oracle uses the MSI Directory, File and Component tables read from the exact MSI via pathcheck.py. ProgramFiles64Folder and APPROOT specify the public Windows path. The probe independently checks equality to GetModuleFileNameA in the guest. The raw report did not change.
