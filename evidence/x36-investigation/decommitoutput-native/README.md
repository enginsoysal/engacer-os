# X36.11 — original installer on the decommit build

Rejected on be1e1aec73f883c9dd8fdba522d149fa44807bf2, development ESP f46048c3f225df03181f5ae8cf827161. The original MSI ran its 95,785,328-byte wrapped installer. All 76 source entries and all 75 provisional core copies were observed by size and SHA-256 across disk snapshots. No vector 13 was observed. Both AMD64 Firefox processes now reached the same first-use refusal at return address 0x1100281a6 as the isolated launch. See isolatedstartup-native for the call-site analysis. This build predates the ntdll memory changes.

Exit codes were 1, 0x8000ffff, 1, 0 in child exit order. The wrapper returned zero. The job returned 1. Independent cold boot on a clone did not find an installed product. The 93 administrative records plus generation total 51,344 bytes. No observed 1117. Use python -B msi/verify.py and python -B cold/verify.py to check the captured failure and its negative controls.
