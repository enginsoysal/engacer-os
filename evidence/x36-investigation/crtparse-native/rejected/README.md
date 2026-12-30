# Independent AMD64 decimal and hexadecimal conversion

One disposable QEMU guest installs a synthetic package with a freestanding PE. The program imports strtod, strtof, wcstod and wcstof from the conversion contract. It tests the C locale only. It does not test a release ISO or supplier binaries.

Each of 100 inputs is passed to the four functions, recording exact IEEE-754 result bits, offset to the remaining text in source units and errno (initially zero) in that order. The guest widens the ASCII input explicitly for UTF-16. The corpus includes signed zeros, empty values, leading whitespace, malformed exponents and prefixes, infinity, NaNs, finite boundaries and subnormal values, extreme exponents, rounding ties, more than 1,500 characters, and 30 seeded decimal inputs. It does not include signaling NaNs or arbitrary Unicode numeric characters.

Windows x64 users can run python -B oracle.py against the host UCRT with an explicit C locale to compare the retained reference. The same case list appears in cases.h and cases.json. Run python -B verify.py for replay. It requires the synthetic MSI identity, static imports, desktop boot identity, runtime, native entry and observed disk report. On exact agreement, negative controls change each of 1,200 report fields separately and update both hashes. Additional mutations remove runtime and CPU evidence and inject a simulated 1117.

## Rejected observation

Run python -B rejected.py for this observation. Strict verify.py must fail for exactly four return bit patterns. Input 66 is the exact halfway value between 1.0 and its next binary64 neighbour, followed by 910 zeroes and a final 1 before the delimiter. Input 67 is the binary32 analogue with 1,010 zeroes followed by a 1. The Windows UCRT rounded these long cases to 1.0. The guest selected the next representable number for both narrow and wide input. Exact rational arithmetic independently verifies that the final digit puts each operand above the midpoint. The guest choice is mathematically closer. All other measured result bits, all offsets and all errno fields match. This observation does not establish a general Windows rounding rule.
