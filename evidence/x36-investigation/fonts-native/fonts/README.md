# Two independent font selections

Two device contexts draw the same challenge-dependent line in six opaque cells. Context A uses a -14 logical height and B uses -28. They swap, then restore their respective stock fonts. The verifier compares glyph masks, changed ink area, and the complete rectangular bounds of each cell with the reported GetTextExtentPoint32W dimensions on QMP images. It also checks untouched pixels outside all cells, a clean background before rendering and different masks on the next launch. Metrics are measured rather than equated to requested LOGFONT heights.

SDK layout assertions cover LOGFONTW. Selected font deletion, stale handles, invalid weight, unsupported italic and context teardown are checked separately. No external fonts or host text rasterization are used by the verifier. Run python -B verify.py for replay.

The first attempt placed text rows 34 pixels apart. Its 35-pixel cells were invalid for clean independent background verification. This repeat uses a 36-pixel pitch, preserving the same text seed, font requests and full-cell checks.
The first postprocessing attempt still used the old row offsets for its negative control, writing an unchanged pixel in the gap between rows. This caused an intentional rejection of replay. initial-controls.py retains that recorder. The corrected replay uses the actual row pitch for mutations, explicitly requires a changed byte and applies the same image checks to the same captured data.
