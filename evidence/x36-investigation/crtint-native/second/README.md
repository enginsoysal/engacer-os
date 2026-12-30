# Independent AMD64 integer conversion checks

One development guest in QEMU installs a synthetic package with a freestanding test executable. The PE imports atoi, strtol, _strtoui64 and _ltoa_s from the conversion contract. The tests use Windows LLP64 widths. The launch does not test a vendor application or release ISO.

Sixty-four input and radix pairs include leading whitespace, signed inputs, decimal and hexadecimal overflows, hexadecimal prefixes without digits, auto-detected bases, invalid radices, a 1,100-digit magnitude, many leading zeros and 18 seeded cases. Each record contains the atoi return and errno, then the return, pointer offset and errno for both strtol and _strtoui64. Sixteen _ltoa_s calls cover invalid radices, capacities including zero, exact sizes, negative numbers, and decimal and binary bounds. Each records the return, errno and all 37 bytes including the surrounding guards.

Run python -B oracle.py on Windows AMD64 to compare with the retained explicit C-locale UCRT reference. The invalid parameter handler is limited to the test thread. Run python -B verify.py for replay. It checks static imports, exact synthetic package identity, guest CPU and disk evidence, and exact reference agreement. It challenges all 1,136 fields separately with recalculated report hashes, followed by runtime removal, CPU removal and artificial 1117.

This is the byte-identical MSI retest. Run python -B verify.py for replay, including the previous mismatch.
The retest resolved 18 discrepancies, but introduced a difference for -1 in radix 10 and capacity 2. Windows leaves the second byte intact while the guest writes 49. Run python -B rejected.py for the rejection evidence.
