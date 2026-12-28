# X36.11 C byte strings on PE32 and PE32+

Two separately compiled freestanding callers resolve six cdecl exports via msvcrt.dll, then reject a missing name. Each MSI is installed on its own clean installed-disk clone. Two processes per guest write distinct reports. Run python verify.py from this directory. The test replays V6 bytes, recorded guest output, actual caller entry samples, guest exit status and deliberate corruptions. The CPU trace can repeat identical entry addresses. Process IDs, exits and the two files establish separate runs.

A random 128-byte input expands into an aligned string of length 8503. A repeated prefix forces the first successful strstr match to begin at offset 4095 and cross a 4 KiB page boundary. An independent Python verifier reconstructs the string and checks the first and last occurrence of all 128 high byte values. Other controls cover NUL itself, bytes hidden behind it, empty needle and haystack, length zero, unsigned byte order and a difference at offset 8192 included or excluded by the supplied length.

Run summarize.py ../dev36 --save after a new local trial to prepare filtered CPU records. Full register state stays local. These are development ESP tests without a new ISO.
