# X36.11 — native C locale decimal and hexadecimal conversion

Independent AMD64 QEMU test on 03cf3de41faec68f0fa898d43ea5b2d8589f3e51. Development boot c1f54ee634b630ae8e5defd98664b2b5. No release image. No storage error 1117 observed.

Run python rejected/rejected.py for the failed exact Windows comparison. Four functions times 100 inputs, checking result bits, errno and consumed input. 1196 of 1200 fields match. Four result bit patterns differ for extremely long inputs just above a rounding midpoint. The positive digit beyond the 800th decimal changes the mathematically correct result. The exact rational check in the replay justifies retaining this difference from Windows. 1200 mutations distinguished.

The original strict verifier remains available and is expected to reject the captured output. The separate host comparison tests/m14/crtparse36.py checks 5021 inputs per function. It reports two long-input differences against Windows and checks their mathematical target separately. Neither test establishes application installation.
