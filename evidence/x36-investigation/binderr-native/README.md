# X36.11 · PE32 import failure reporting

Development build 4eb6219d477c3c906111c5d78e58ae0f, source ec1975d71bd911564ff574eb3eac6d08919d4500, trimmed ESP SHA-256 6dab5082d9ab5fe237132270e177f27a6c5240a371eb07c7d684704531f3753a.

[Independent loader challenge](loader) uses the same symbol in two different modules in two separate i386 processes. Both return 127 for the missing USER32 export and 126 for an absent private DLL. The third DLL chain computes a challenge-dependent result after both failures. The verifier rejected 126 altered reports and false diagnostics. [Memory regression](regression) exercises both architectures.

[Original setup children](vendor) each tried UAC.dll twice. The first unresolved import recorded between map and unmap on every attempt is USER32.dll UnhookWindowsHookEx. The actual return is NULL with error 127. The previous [error 126](../globalgrow-native) obscured the missing export. See [static inventory](dllinventory.log) for all 12 missing names. The other 11 are static findings.

Five QEMU boots. No observed 1117. Continued filesystem activity after detach does not prove installation or a successful child exit. No ISO was generated.
