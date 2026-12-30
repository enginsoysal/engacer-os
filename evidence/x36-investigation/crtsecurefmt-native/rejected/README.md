# Secure narrow formatting and wide-file output

The synthetic AMD64 caller statically imports __stdio_common_vsnprintf_s and __stdio_common_vfwprintf_s. There are 34 narrow buffer tests, covering options 0, 1, 2 and 4, explicit limits, truncate mode, embedded nulls, invalid capacity, integer and string formatting. Another ten calls write the same values through two separate streams, one binary and one text. The inputs include a 300-digit padded number, line feeds, a null character, U+00E9 and U+03A9.

Run python -B oracle.py on Windows AMD64 to check the retained reference with the explicit C locale. It uses two temporary files. The invalid parameter handler is limited to the oracle thread. Run python -B verify.py for replay. It requires exact Windows return values, errno, all buffer bytes with guards and both output files. It also checks package identity, static imports, machine entry, disk evidence and 137 rejected changes including a simulated storage error 1117. Only the QEMU development guest was exercised.

## Rejected

Case 43 in text mode returned -1 with errno 42. The guest wrote only X for X followed by Greek capital omega and Y. Windows returned 3 with errno 0 and wrote X?Y. Run python -B rejected.py for exact rejection and for mutation checks on all 44 observations.
