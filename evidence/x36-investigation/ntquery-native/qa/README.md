# Native current-process memory query

Run python -B verify.py for replay. A freestanding AMD64 guest application imported NtQueryVirtualMemory from NTDLL. It reserved five pages and committed three internal pages. A decommit of a small unaligned range within the middle one split the committed range. A subsequent recommit had to restore zero bytes on that page while preserving two neighboring samples chosen from the per-build challenge. The expected ranges are derived independently of VirtualQuery. A second check compares the entire 48-byte descriptor to VirtualQuery on the same address.

The test checks output and return-size guards, last error, a larger buffer, a short buffer, an omitted return-size pointer, invalid arguments and rejection of the unmapped provider identity 0x70010000. It tests only the current private address space. The diagnostic uses a development ESP in QEMU and does not establish support for arbitrary information classes or processes.
