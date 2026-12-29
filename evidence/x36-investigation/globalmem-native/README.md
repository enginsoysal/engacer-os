# X36.11 · Global memory objects

Developer build ff7c457ee13c8ae4f12a9635a8bdb5ed78ac8d5e. Trimmed ESP SHA-256 c390404773d89f6386d5cef361826c929134de084c9de90dc00da534145dae2d. Kernel identity in layout.log.

Both ABIs use the shared global-memory146.inc object table. The i386 adapter uses native process pages and its own pointer-sized movable tokens. [Independent tests](memory) call GlobalAlloc, GlobalFree, GlobalLock, GlobalUnlock, GlobalSize, GlobalFlags and GlobalHandle. Two processes on each architecture exercise fixed and movable buffers spanning a page boundary. Host checks regenerate the expected bytes and check lock counts, the final unlock, zero-length objects and stale movable handles after slot reuse. The verifier rejected 9,596 changed memory reports. [Popup regression](regression).

Limits remain at 128 concurrent objects and 24 MiB per allocation in this API. This is not a test of maximum allocations, concurrent access or general heap compatibility. [Both original helpers](vendor) still stop before entry at USER32.dll!OpenClipboard. Run python frontier.py for 42 absent bindings of 165. Global memory is a prerequisite for clipboard ownership transfer. No release ISO.

No storage error 1117 observed in six boots. Including regressions and vendor runs, 9,776 changed reports were rejected.
