# AMD64 utility, string and conversion imports
Run python -B verify.py for replay. Windows reference calls are in oracle.py and use the explicit C locale. The separate localecheck.py measures exact ctype return values on this host before and after switching LC_CTYPE to C. For A, isalpha and isalnum changed from 257 in Dutch_Netherlands.1252 to 1 in C. For a the values changed from 258 to 2. A nonzero boolean result does not guarantee bitmask equality.
The program records all 257 C-locale cases for each function, 22 strtoul conversions with end offsets and errno, string contents and guards, and all 96 independently keyed records after qsort. The descending comparator must run during sorting and during both searches, including a missing key.
## Rejected build
Run python -B rejected.py for exact mismatch replay. Engacer returned 257 and 258 instead of 1 and 2 for both isalpha and isalnum on all 52 ASCII letters. The strict verifier rejects all 104 differences.
