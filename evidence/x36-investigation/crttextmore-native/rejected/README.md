# Independent AMD64 C locale and float comparisons

An isolated QEMU guest installs and launches an independent test package. The caller imports five string functions and three math functions from the named contracts. The first 327 recorded values include comparison signs, errno, copy destinations and guards, token starting positions and continuation pointers, token storage including guards and exact binary representations of floating-point results. The guest then calls towlower on each of the 65,536 possible UTF-16 code units, recording every changed pair and a count. Unchanged values use the identity mapping.

Run python -B oracle.py on Windows AMD64 to reproduce the explicit UCRT C locale results. The invalid parameter handler is limited to the oracle thread. The host Python process used a Dutch character-type locale before explicit initialization. Other locales are outside this comparison.

Run python -B verify.py for replay. It checks package identity, static imports, machine entry, disk evidence and 333 mutations covering all result fields, case-table metadata and data, missing CPU and runtime records and a simulated storage error 1117.

## Rejected

Explicit C locale differs at 247 towlower inputs and five _wcsnicmp signs. The remaining fields match. Run python -B rejected.py for exact rejection and for mutation checks. The extra mappings are documented in differences.json as input, UCRT C result, guest result.
