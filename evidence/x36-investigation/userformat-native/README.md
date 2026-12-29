# X36.11 · Native USER32 formatting and character movement

Development source 237615f59febe7685f28d2bcd90f9a82ea9d6dac. Trimmed ESP SHA-256 46c9fd12a0a0ad03b7758e3b15f6b78948b5de2edb9bf1b53daa817d3cd6085a. The [ELF check](layout.log) uses [layout36.py](../images-native/layout36.py). Development QEMU boots use no ISO.

The same freestanding source consumes i386 cdecl arguments and AMD64 Microsoft ABI arguments. A [Windows-only host comparison](compare-format.py) compiled the AMD64 source separately and compared 2,048 seeded integer cases with Windows USER32. No differences were observed. Disabling zero padding produced 198 mismatches. Windows is a test reference only.

[Independent guest tests](format) compared two different string sets on each ABI with Windows x86 and AMD64 oracles. The callers checked output, lengths and surrounding memory. Up to 1,023 units plus a terminator are supported. An output of 1,024 units returned error 122. Unsupported floating point returned error 50. Those rejection paths describe Engacer behavior, not a claim of identical Windows errors. The test rejected 572 altered reports and two incorrect CPU topologies.

The formatting subset handles integers, characters and strings. Cross-encoding conversions are ASCII-only. Narrow navigation uses the Engacer UTF-8 code page. Wide navigation handles selected combining ranges and the observed high-surrogate continuation behavior, not complete Unicode grapheme boundaries. The legacy wsprintf signatures receive no destination capacity. As on Windows, callers must supply sufficient space.

Run compare-format.py from the source root on Windows with clang, or replay the recorded checks with the individual verify.py scripts. The latter do not launch QEMU.

The [queue regression](regression) passed. Six boots rejected 972 report mutations, eight pixel changes and six false topologies. No storage error 1117 was observed. Both [original helpers](vendor) stopped before entry at USER32.dll!MessageBoxIndirectW. Each lacks 58 of 165 static import bindings. No ISO was created.
