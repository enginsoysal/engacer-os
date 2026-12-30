# X36.11 — native direct-colour bitmap conversion

The same AMD64 test MSI ran three times. Initial a50c944251a606504c0dfa883d440c5108ec907c (be6360ce63f8f2792d6e2de24317c84d) disagreed on 20 colour channels and one COM identity field. Intermediate 01aaf00e408df38b28bf87e0df9aa6e7e3a7099b (52efc2a0d3eee96bd3b6921f5c9b77d0) corrected the channels. Run python -B rejected/rejected.py and python -B rounding/rejected.py.

Final group test ce500ac1a6189fe33aa14ed0e4817d441dfed7ff (d1d37380acf6aaa76f43be82b21fc551) also gave identity conversions a separate interface lifetime. All 858 fields matched. Eight conversions, source lifetime, crop, stride, resolution, source errors and short buffers checked. 862 mutations rejected, no 1117 seen. Run python -B qa/verify.py. This is pixel conversion only, not encoded image decoding or full WIC support.
