# Independent AMD64 C-calendar checks

A disposable Engacer development guest installs and launches a freestanding test executable using a synthetic MSI. It statically imports all eight time-contract symbols under test.

The Windows AMD64 UCRT reference uses setlocale(LC_ALL,"C") explicitly. Run python -B oracle.py on Windows to compare with the retained output. The guest and reference consume the same twelve tm structures, including 2015–2016, 2019–2020, 2020–2021, 2024–2025 ISO year boundaries, a Sunday, a Monday and a leap day. Randomized time fields are fixed in the case data. Both narrow and wide formatting calls alternate between a null snapshot and a real, independently allocated snapshot returned by _Gettnames or _W_Gettnames. The guest frees all snapshots and all four returned day/month lists.

The report includes exact string data and return lengths for formatted dates, the day/month lists, object existence, short buffer errors and guard values, exact capacity and rejection of an unknown specifier. Error behavior on invalid requests is checked against the declared Engacer contract. The Windows comparison covers valid calls. There is no timezone, named locale or supplier application claim.

Run python -B verify.py for replay. It requires the complete static imports, exact MSI identity and native runtime, guest CPU and disk evidence, and exact comparison of reports. It tests rehashed changes to all 64 scalar positions and 28 text fields, runtime and CPU removal and simulated 1117 after a match.

This is the byte-identical MSI retest. Run python -B verify.py for replay, including the previous mismatch.