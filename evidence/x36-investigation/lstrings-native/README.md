# X36.11 · String copy and invariant comparison

Source 04e2be9525c056649bb4ef9e08c6e78e26860923, trimmed development ESP 0a28e266467c63473214fa5ac0a499bc2020783ae9ab3aed63a2a28639930f81.

[Independent x86 and AMD64 callers](strings) exercised lstrcpyA, lstrcpynW, lstrcmpiA and lstrcmpiW. Capacity is in UTF-16 code units. The probes check the terminator, surrounding sentinels, truncated pairs, invalid lengths and null arguments. The comparison uses the existing invariant simple case fold with CP1252 for A and UTF-16 for W. This does not claim Windows locale-specific ordering or full case expansion. Four processes checked 208 fields each and controls rejected 828 altered reports.

[Original setup children](vendor) stopped at KERNEL32.dll!GetTempFileNameW before entry on all four launches. Each lacks 12 of 165 static bindings. [Font regression](regression) uses the same development image. Run python -B verify.py in each kit. No installation or release acceptance.

The six independent QEMU boots rejected 1304 altered reports and 28 pixel mutations. No indication of storage error 1117.
