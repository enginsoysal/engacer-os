# X36.11 — VERSION.dll observed immediately before the installer fault

Original MSI on the development ESP from ../siddata-native (931deeee8b69c4b83f8edcc15d1176510e33a9bf). Developer-run QEMU. No ISO. Raw serial SHA-256 9951ea019caa4d81ef774f643ec4e2728631c6ba985b890f36787c6f95098008. Run python msi/verify.py to replay the negative outcome and 14 altered evidence checks.

All 76 archive files matched across V6 samples. Two empty logs were seen under the pending product. The previously missing two SID imports no longer appear in the failures. The remaining observed imports were TerminateProcess, LookupAccountNameW and OpenThreadToken. This run predates the process-lifecycle change. The final logged module failure was VERSION.dll (126), followed by an access violation at address zero. The order establishes a candidate for retesting. No proof of causality or installation. Eighteen additional entries remained, no product registration or observed 1117.
