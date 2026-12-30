# X36.11 — native date and time formatting

Independent QEMU development boot 566b9cbc9d88100dff5742c19b46c638, build f94cd0cd9cd4536dd6c8f2908d5485050db987b5. All 80 Windows cases matched including buffer checks, leap dates, recalculated day of week, 12 and 24 hour times and custom patterns. 515 mutations rejected, no 1117 observed. Scope limited to invariant and en-US formatting, Gregorian dates and the patterns and flags under test. Replay with python -B qa/verify.py.
