# X36.11 — the complete installer advances and faults

Same development build and inputs as [stageparents-native](../stageparents-native), source 1d8d775dc41092d4f40e10656de8c77ba1335e46. Developer-run QEMU experiment with the original Firefox MSI. Run python msi/verify.py to check the observation, nine trace mutations and five mutations of extracted-file evidence. Decompressed guest.log SHA-256 7b2c71f4ae402535f8cb40e30bb4f439dbad9e31d323bcb15310dd680689b364.

All 76 archive entries matched independent sizes and hashes across V6 samples. Four directory checks now see existing directories. The guest mapped System.dll and UAC.dll. Two empty log files were observed under the pending application directory. No installed product remained. The final snapshot has 18 additional entries, including metadata. Cleanup is not certified.

Three import failures name TerminateProcess, ConvertStringSidToSidW and FreeSid. A final LoadLibraryExW returned zero (error 126), then PID 10 faulted at address zero with exit 0xc0000005. The module name and causality are unproven. PID 9 exited zero, but Engacer reported the failed child. No 1117 signature. No release.
