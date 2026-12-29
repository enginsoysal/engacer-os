# Two independent font selections

Two device contexts draw the same challenge-dependent line in six opaque cells. Context A uses a -14 logical height and B uses -28. They swap, then restore their respective stock fonts. The verifier compares glyph masks, changed ink area, and the complete rectangular bounds of each cell with the reported GetTextExtentPoint32W dimensions on QMP images. It also checks untouched pixels outside all cells, a clean background before rendering and different masks on the next launch. Metrics are measured rather than equated to requested LOGFONT heights.

SDK layout assertions cover LOGFONTW. Selected font deletion, stale handles, invalid weight, unsupported italic and context teardown are checked separately. No external fonts or host text rasterization are used by the verifier. Run python -B verify.py for replay.
Rejected first attempt. Run python -B rejected.py. The 34-pixel row spacing in this probe was insufficient for the measured 35-pixel extent. This set is not a pass.
