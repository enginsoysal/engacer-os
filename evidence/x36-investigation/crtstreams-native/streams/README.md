# Independent AMD64 stream block and position tests

An isolated QEMU development guest installs and launches an independently compiled PE through its MSI. It statically imports eleven new stdio names plus three earlier stream APIs. The scope is binary streams. No other locale, wide text transcoding, vendor application or release ISO is covered.

The guest generates 69,649 bytes from a fresh 128-byte seed. It writes 4,097 complete 17-byte elements, then reads in 16-byte elements. The final partial element is read but does not increment the complete-element count. The check covers all bytes in the guest, guard bytes beyond EOF, and full independent V6 extraction at completion and on stop. The file restart.bin is a test filename and does not indicate a second boot.

The guest checks standard streams, byte pushback across EOF, the one-slot limit, logical positioning with pending input, absolute and relative seeking, saved-position restore, null position pointers, invalid origins and overflowing element sizes. A second binary file contains three UTF-16 code units, including a surrogate pair. Its exact bytes are independently reconstructed from Unicode scalar values. The test seeks only within this fixture and does not prove offsets beyond 4 GiB.

Run python -B verify.py for replay. It checks all report words, applies separately rehashed mutations to the main and UTF-16 data, and challenges runtime identity, the 1117 monitor and user-mode execution evidence.
