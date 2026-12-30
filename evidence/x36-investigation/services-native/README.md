# X36.11 · Installation-local Windows service queries

OpenSCManagerW, OpenServiceW, QueryServiceStatus and CloseServiceHandle share the native service grant table logic and registry string reader across both architectures. The existing installation-specific HKCU registration and process status are used. A stopped service is meaningful only after the registration and ImagePath have been validated. Running state comes from the matching service in the caller’s installation. The existing service manager accepts local calls only and uses 16 grant slots per process. This work does not add a remote manager, system-wide services, or x86 service creation and startup.

## Rejected build

[First independent run](rejected-A/results) on source 35afc9635fc8cd2ca1a68f851f41424c1fe1918e, development ESP 35662ebadfac02146ebed5897b4a637af6216e72634d011b1a60fd3dca527a18. The first adapter passed a Boolean write flag as an access mask. A read became access zero and a write became a read check. Both i386 processes failed on valid service names with 123. Both x64 parents could start and stop their worker, but both x86 status children exited 86. Run rejected.py in the results directory.

## Correction

Source b7caba8cd0ede6a44c78c2696777fd2e51b5dc02 maps reads to mask 1 and writes to mask 2. The tests compare the same requests on either side of the change and additionally probe output to read-only storage.

Development ESP 9c0b515461e810a99155fc855b931f151b0b329b745d130486c1ca2efa1b2381. [Queries](queries) confirmed stopped and running states including two i386 clients reporting the actual x64 worker status. Each ABI rejected 254 altered reports. [Read-only outputs](readonly) returned 998 and retained all seven DWORDs. [Keyboard regression](regression) passed. [Both original setup programs](vendor) stopped at UnhookWindowsHookEx during DLL binding. Six unresolved imports. No observed 1117 across eight B boots, no final ISO.
