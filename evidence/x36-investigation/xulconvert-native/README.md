# X36.11 — native AMD64 string, utility and conversion imports

The initial guest run on 23cec269a61d6c2976c3f4e9e3e24681a8b84cc4 (boot c4f77be16e8ebe8980e955ab36962d86) failed four comparisons. Run python -B rejected/rejected.py for the retained failure. Two range cases changed errno in atof and two strncpy_s errors left a different last byte. The independent browser probe on that revision found 58 fewer missing imports than P, comprising 40 math and 18 conversion, string and utility slots. Run python -B isolated/verify.py. XUL still had 51 missing and 120 unavailable-on-call slots. Browser start failed.

The corrected build 2b6b9e368fe791c2ab1bb9ad3fe187a93703cd75 (boot 144145376b073d8c3c9dc4fcdb7b3dff) ran the same MSI 2cb5481063bdedb16f268161b72cb219cda913437834c7df4aac99ef4ee6b62a. Run python -B qa/verify.py. All 4,151 fields in 825 rows matched, 828 mutations rejected. No 1117 seen in these development trials. The browser comparison is from the earlier build only.
