# X36.11 C byte operations on PE32 and PE32+

Two separately compiled freestanding callers resolve four cdecl exports via msvcrt.dll, then reject a missing name. Each MSI is installed on its own clean installed-disk clone. Two processes per guest write distinct reports. Run python verify.py from this directory. The test replays V6 bytes, recorded guest output, actual caller entry samples, guest exit status and deliberate corruptions. The CPU trace can repeat identical entry addresses. Process IDs, exits and the two files establish separate runs.

A random 128-byte input expands into an 8704-byte source with different values per block. Each report contains five complete destination snapshots including guard regions. The verifier reconstructs each step with independent Python slices. The operations cover unaligned multi-page memcpy, overlapping memmove to a higher then lower address, memset with a value above 255, zero lengths and self-move. Comparison checks include unsigned byte order and a final-byte difference that must be ignored when the length is one shorter. Return pointers are checked. These tests do not imply a complete C runtime.

Run summarize.py ../dev36 --save after a new local trial to prepare filtered CPU records. Full register state stays local. These are development ESP tests without a new ISO.
