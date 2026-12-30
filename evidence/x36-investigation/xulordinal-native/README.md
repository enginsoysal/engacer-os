# X36.11 — native counted UTF-16 comparison

Development build b822a49be486c97d1f658348163e27fad146586b, boot 7225adc4ff0a10d38eba7d2325349426. The first run with reversible Python Unicode 15 uppercase returned 197 different results. Its independent capture and rejected.py are retained under rejected. The corrected native code uses reversible single-unit uppercase from the Unicode 5.1 standard, generated offline by tools/build/ordinal36.py from https://www.unicode.org/Public/5.1.0/ucd/UnicodeData.txt under the existing Unicode license. No Windows lookup at runtime.

The same MSI and reference passed all 6,586 comparisons on the new build. Each capture rejected 515 mutations. No 1117 observed. This is ordinal comparison, not language-specific collation or exhaustive equivalence across all Windows versions. Replay with python -B rejected/rejected.py and python -B qa/verify.py.
