# AMD64 XUL string, utility and conversion imports
Run python -B verify.py for replay. Use python -B oracle.py on Windows to compare Windows UCRT C locale results across 18 imports and 825 rows. The comparison covers all byte classification masks, additional wide characters, signed lexical comparison, case conversion with guard areas, secure copy bounds and truncation, multibyte state, query mode and consumed input position, decimal, octal and hexadecimal parsing including overflow and end pointers, conversion to strings in five radices, and signed quotient and remainder pairs. The data includes 64-bit overflow strings and edge values. Division by zero and undefined signed division overflow are excluded. Results are specific to the C locale.

## Rejected build
The strict verifier fails. Run python -B rejected.py for the independent reproduction or python -B showdiff.py for the complete mismatches.
