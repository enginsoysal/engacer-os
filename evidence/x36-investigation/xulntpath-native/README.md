# X36.11 — native NT counted strings, path and handle calls

Development build b022cba6bba627cd8904fb10d93eea61e41a457a. Boot 0c8521ef2d78dceab729cbf8826b119d. Six path inputs, borrowed and owned memory, final component pointers, native heap release and closed handle rejection. The independent AMD64 test checked 128 persisted V6 bytes and rejected 433 mutations. No 1117 observed. Limited to the guest paths and handles tested. Run python -B qa/verify.py.
