# X36.11 · Native UTF-16 line drawing

Development commit b7e77db01c0b378421592095a8a933ccb4b760cc. Trimmed ESP SHA-256 02c723a35e4db262790744ba3c7ff53c918314a822ba21bd2c0a369f85d6f41f. Kernel [layout](layout.log) verified with [layout36.py](../images-native/layout36.py). This uses installed QEMU development disks with a development ESP, not a release ISO.

Both Windows ABIs now use shared single-line layout arithmetic. The i386 default font is measured by the native compositor. The AMD64 path uses the selected font. The [text probes](text) check actual output against the baseline, opaque and transparent modes, measured bounds, centered DrawTextW versus TextOutW, a partial glyph crop and stale contexts. Each session measured 96 × 20 pixels. The two ABI clients matched byte for byte within a session. The letter patterns changed across sessions. The acceptance checks rejected 264 modified text reports and twelve modified images. Run text/verify.py and text/negative.py with Python and Pillow for archived observations, not a fresh boot.

Scope is deliberately narrow. Native drawing handles selected single-line flags, 159 UTF-16 units at most, and default i386 font metrics. Multiline painting, word wrapping, accelerator underlining and arbitrary custom fonts on i386 remain unsupported. An AMD64 measurement path for multiple lines predates this work. Matching client images do not verify arbitrary font shaping.

Both [original helpers](vendor) stop before their entry point at USER32.dll!DispatchMessageW. The [static inventory](frontier.log) still lacks 67 of 165 bindings per helper. Neither browser has been installed or opened. The individual verifier scripts and inputs in this folder are development evidence only.

The [partial-paint regression](regression) passed. Six QEMU boots rejected 784 modified reports, six false topologies and twenty changed images. No storage error 1117 was observed.
