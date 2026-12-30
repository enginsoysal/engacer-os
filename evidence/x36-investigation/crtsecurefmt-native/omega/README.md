# Wide formatted arguments versus literal text

A dedicated synthetic AMD64 MSI exercises __stdio_common_vfwprintf_s alone with fopen and fclose. It sends the same three characters X, Greek capital omega and Y as both a literal format string and a %ls substitution. Each form is tested under options 0 and 4 in binary and text streams. The compiler omitted the inactive narrow branch from this specialized executable. The import check therefore verifies just the three active imports.

The Windows AMD64 UCRT reference with setlocale(0, "C") yields four copies of X, omega, Y as UTF-16LE in binary mode. In text mode the substitution emits X?Y successfully, whereas the literal emits X and fails with errno 42. The retained text file therefore contains X?YXX?YX.

Run python -B oracle.py on Windows AMD64 to reproduce the two temporary stream references. Run python -B verify.py for replay against the QEMU development guest, including 29 changes to reported fields, stream bytes, CPU records, runtime data and storage error 1117.
