# X36.11 — native AMD64 CRT startup, strings, thread and heap

Initial source 3d8d79307e4b33dd42be56a430d07921b261a4e0. Development ESP 8ffa6f7e0c545608c48e8a7c5e853c163dc8bf2c41d4682f7bea3b24702e6ac7.
Retested source e8dc2861915bfcb3f086c9de23f03bbc38694bb4. Development ESP 05e53e649c1caa53c9f0ebff87e9e19c0fd1e4f6e77cac707665bdee3465cf1c. No release ISO.

Run python -B rejected/rejected.py for the failed UTF-16 case and the host locale discrepancy. The reference host default and explicit C classification differed for 108 values. The supported classification is the C locale only. Four UTF-16 units still differed on a range error. That copy was corrected. Run python -B text/verify.py for the byte-identical MSI retest including 18 contract imports. No 1117 observed.

Run python -B startup/verify.py for the ten startup imports, separate termination tables, 97 ordered registrations, a second table, re-use, process callbacks, argument modes and environment. The first path assertion used an internal disk path. The MSI tables independently establish the Windows view for the corrected check. See startup/README.md. No claim for wildcard expansion, arbitrary locales or all exception paths.

Run python -B inventory/verify.py for static direct-import counts. inventory/table.py used this build's WINDOWS8.ELF and corresponding WINDOWS8-debug.ELF, with supplier imports from contractoutput-native/cold. Name absence and registered refusals are separate indicators. Names found in the image do not prove binding or correctness. MSVCP140.dll has 185 direct entries, 66 names absent and 8 explicit refusals in this classification. No browser launch or completed install is claimed. The latest full package test was on f82e7e99.

[Microsoft CRT callback table reference](https://learn.microsoft.com/en-us/cpp/c-runtime-library/execute-onexit-table-initialize-onexit-table-register-onexit-function)
