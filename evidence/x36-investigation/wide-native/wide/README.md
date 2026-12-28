# X36.11 wide strings on PE32 and PE32+

Two separately compiled freestanding callers resolve wcsstr, wcslen and wcscmp via msvcrt.dll, then reject a missing name. Each MSI is installed on its own clean installed-disk clone. Two processes per guest write distinct reports. Run python verify.py from this directory. The test replays V6 bytes, recorded guest output, actual caller entry samples, guest exit status and deliberate corruptions. The CPU trace can repeat identical entry addresses. Process IDs, exits and the two files establish separate runs.

A random 128-byte input expands into an aligned string of 4503 UTF-16 code units. A repeated high surrogate forces a two-unit match at index 2047, crossing a 4 KiB page boundary. An independent Python verifier reconstructs the string as individual units and checks the first occurrence of 64 selected substrings. Other controls cover low-surrogate-only search, NUL termination, empty strings, unsigned comparison, and a difference at index 4096. No Unicode normalization or collation is claimed.

Run summarize.py ../dev36 --save after a new local trial to prepare filtered CPU records. Full register state stays local. These are development ESP tests without a new ISO.
