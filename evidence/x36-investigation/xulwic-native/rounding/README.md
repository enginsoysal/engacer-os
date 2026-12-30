# AMD64 conversion from a caller-owned IWICBitmapSource
Run python -B verify.py for replay. Windows reference in oracle.py builds the same probe as a Windows DLL with clang and lld. Eight trials convert a 5 by 3 synthetic image covering BGR, BGRA, PBGRA, RGB, RGBA and identity conversion. Alpha varies between 0, 33, 127 and 255. The caller releases its source reference immediately after conversion and checks the final source lifetime. Verification includes image data, a subrectangle, row stride, guards, 113 by 121 DPI resolution, short buffer and stride, and propagation of a source failure. This does not cover encoded image formats.

This is the byte-identical MSI retest. Run python -B verify.py for replay, including the previous mismatch.
## Rejected build
The original verifier rejects this capture. Run python -B rejected.py for exact replay of all differences. First observed differences, reported as tuples of zero-based index, guest result, and Windows result are [(748, '0x1', '0x0')].
The twenty reversed premultiplication differences from the initial capture are absent. Field 748 measures identity of the interface pointer on BGRA to BGRA conversion.
