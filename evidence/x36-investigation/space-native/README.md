# X36.11 · Disk capacity and used clusters

Source 5602179f7a4c1d99a935d86dd55e52a2188047ae, development ESP 44acab260ac8ab0132c9cc8f70d6416f670b33a27834882265f825bef50dfc26. GetDiskFreeSpaceW reports the native V6 data area in 4 KiB allocation units and 512-byte logical sectors, independent of the physical sector size.

[First rejection](rejected-A) counted only file contents. The [full measurements](volume) record the file metadata as well. On both architectures the first payload occupied three blocks plus one metadata block. Free space went from 225685 to 225681 and back. The next payload occupied four plus one, going from 225683 to 225678 and back. Total capacity stayed at 226144 blocks. This measures the test volume only.

The initial tree comparison also rejected the two directories created for the user metadata on first write. The original check is retained. The corrected verifier checks their identities, directory kind and zero data allocation. Both persist across the next launch. Run python -B verify.py in volume, [temporary file regression](regression) and [original helper checks](vendor). Run rejected.py in rejected-A.

Both original setup children stop before entry at KERNEL32.dll!SetErrorMode. Each lacks nine static bindings of 165. No successful installation or final ISO.

No storage error 1117 observed in the available logs.
