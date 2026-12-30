# AMD64 NTDLL memory functions

Run `python -B verify.py` from this folder. This is a private development ESP boot in QEMU using an ordinary MSI for a freestanding test executable. The image imports all five functions and also calls each by a pointer obtained with GetProcAddress. A missing name is required to remain unavailable.

The guest tests ten lengths from zero to 569 bytes, including a 520-byte zero fill, a high-byte mismatch and both directions of overlapping moves. An independent Python model derives results from the per-build challenge. The 600-byte destination, including both guards, is checked by checksum after each change. Negative replay mutates each recorded field while retaining consistent file hashes, then independently changes runtime identity, the storage error marker and the CPU evidence.

This probe checks the five functions against controlled inputs. It does not establish a successful application launch or general Win32 compatibility.
