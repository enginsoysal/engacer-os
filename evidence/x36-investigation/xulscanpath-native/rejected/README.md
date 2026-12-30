# AMD64 UTF-16 scans and path canonicalization
Run python -B verify.py for replay. Use python -B oracle.py on Windows to repeat the UCRT C-locale and Windows PathCchCanonicalize comparisons. The fixture checks the return code, errno for scans and all 96 bytes of each guarded output. Cases cover ordinary and legacy wide modes, scansets, integers and signed floating point values, UTF-16 surrogate pairs, explicit length limits, incomplete input, relative and UNC paths, rooted drives, dot components and insufficient capacity. PathCch calls only process strings and make no network or disk requests.

## Rejected build
The strict verifier fails. Run python -B rejected.py for the independent reproduction of rows [36, 74, 82, 84, 85, 88, 90, 92, 94, 95, 96, 106, 107, 108, 111] using zero-based indices into cases.h.

Run python -B semantics.py for a separate count of differences in documented output. Rows 36 and 74 differ in assignment count on a partial %3lc. Rows 106 and 111 differ in HRESULT and returned path. The other eleven discrepancies affect only scratch data inside the supplied buffer after the terminating NUL. The comparison retains every outer guard byte and all bytes up to and including the terminating NUL.
