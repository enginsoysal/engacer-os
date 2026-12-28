# X36.11 · Growing-file checkpoints

Source d4e4ed507cf29714a8acf4e26eff0d1c82791e2c, development ESP 3e74edfc947de92dbe6d05e818c6fcca. Four QEMU boots. No observed 1117. No ISO.

[Guest observations](files/README.md) repeat the same x86/x64 inputs and digests before and after overwrite. QA rejected 302 altered records, two false disk digests and two incorrect CPU topologies. Host controls caught 26 loader and eight resize mutations.

[Original helpers](vendor/README.md) reached 1,522 Firefox and 1,246 Thunderbird writes. Firefox xul.dll (180,460,160 bytes) and Thunderbird xul.dll (177,954,432 bytes) matched the original archives. The prior 112 failure did not recur on these disks. V6 still needs contiguous space. Both child launches stopped at RegEnumKeyW, with later USER32 failure. Neither installed. Directory and attribute errors and 76/59 remaining records require follow-up. QA rejected 44 altered observations. Replay with python -B files/verify.py and python -B vendor/verify.py.

[Import inventory](inventory.log) counts named imports, gaps in the i386 table and same-name API8 entries among gaps, followed by gap names. Both setup programs have 165 imports and the same 114 gaps. The 88 matching API8 names require behavioral checks. Recompute in a full checkout with python -B inventory.py DIR 7z where DIR contains the two vendor MSIs named firefox.msi and thunderbird.msi. Host-only archive inspection requires 7z and llvm-readobj.
