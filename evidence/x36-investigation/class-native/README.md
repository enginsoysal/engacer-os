# X36.11 · Native application window classes

Developer source d26b964a5fa5f52f794b09c41136350c7667ebe0. Trimmed ESP SHA-256 3f04a364e6593d26ea8fad38cf0053edf323a0a4d3491d7d323166d1b7cf42f0. Kernel identity in layout.log.

[Independent class tests](classes) register their own procedure in each Windows executable. QEMU recorded 26 CPL3 visits per architecture. Two windows of the same class share a cursor. The application opens windows by name and atom, handles creation and destruction, refuses removal while in use and registers again without reusing the stale atom. [Placement regression](regression). This does not prove complete resource, class-extra, Unicode case-folding or cross-thread semantics. The i386 implementation currently limits the registry to 64 classes and names to 63 UTF-16 units.

The 32,992 byte i386 code image now starts at 0x40100000 with separate NX state at 0x40140000. The former 32 KiB reservation was too small. The build rejects overlap with module handles or the PE relocation area. From the repository root run python evidence/x36-investigation/class-native/check_sections.py with clang and ld.lld on PATH. The linker accepts exact limits and rejects a one-byte overrun of either section.

[Original helpers](vendor) stop before entry at USER32.dll!GetSystemMenu. Run python frontier.py for 28 absent bindings of 165. No successful installation or final ISO.

Six guest boots without an observed 1117 indication. Verification rejected 920 changed reports, 20 placement errors and six incorrect CPU topologies.
