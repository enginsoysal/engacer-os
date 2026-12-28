# X36.11 C byte and wide string copies on PE32 and PE32+

Two separately compiled freestanding callers resolve strcpy, strcat, strncpy, wcscpy, wcscat and wcsncpy via msvcrt.dll, then reject a missing name. Each MSI is installed on its own clean installed-disk clone. Two processes per guest write distinct reports. Run python verify.py from this directory. The test replays V6 bytes, recorded guest output, actual caller entry samples, guest exit status and deliberate corruptions. The CPU trace can repeat identical entry addresses. Process IDs, exits and the two files establish separate runs.

A random 128-byte input expands into aligned byte and UTF-16 strings with high byte values and a surrogate pair spanning a page boundary. For each of six operations the caller records both complete destinations including guard bytes. Independent Python slices check the resulting bytes and return pointers after a full copy, append, truncation without terminator, zero padding, zero count and a count equal to the exact source length. The truncated wide result ends with a high surrogate because wcsncpy counts individual code units.

Run summarize.py ../dev36 --save after a new local trial to prepare filtered CPU records. Full register state stays local. These are development ESP tests without a new ISO.
