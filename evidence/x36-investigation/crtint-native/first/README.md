# Independent AMD64 integer conversion checks

One development guest in QEMU installs a synthetic package with a freestanding test executable. The PE imports atoi, strtol, _strtoui64 and _ltoa_s from the conversion contract. The tests use Windows LLP64 widths. The launch does not test a vendor application or release ISO.

Sixty-four input and radix pairs include leading whitespace, signed inputs, decimal and hexadecimal overflows, hexadecimal prefixes without digits, auto-detected bases, invalid radices, a 1,100-digit magnitude, many leading zeros and 18 seeded cases. Each record contains the atoi return and errno, then the return, pointer offset and errno for both strtol and _strtoui64. Sixteen _ltoa_s calls cover invalid radices, capacities including zero, exact sizes, negative numbers, and decimal and binary bounds. Each records the return, errno and all 37 bytes including the surrounding guards.

Run python -B oracle.py on Windows AMD64 to compare with the retained explicit C-locale UCRT reference. The invalid parameter handler is limited to the test thread. Run python -B verify.py for replay. It checks static imports, exact synthetic package identity, guest CPU and disk evidence, and exact reference agreement. It challenges all 1,136 fields separately with recalculated report hashes, followed by runtime removal, CPU removal and artificial 1117.

## Rejected observation

Run python -B rejected.py for this observation. Strict verify.py must fail only on 18 residual bytes beyond the first NUL in three insufficient-capacity _ltoa_s calls. The Windows UCRT retained digits whereas the guest preserved the original sentinel. The initial NUL, errno, return and outer guard bytes agree on those errors. No output beyond the supplied capacity is inferred.
