# X36.11 — native C locale strings, one difference retained

Independent AMD64 QEMU test on 6201a70fdab9b8d02adc04ac55f03a248dacd24b. Development boot 3a64843a0bbc1df7e962bd42a292bf91. No release image or installation claim.

Run python rejected/rejected.py. The strict comparison was rejected on one of 670 fields across 13 imports. With a non-null buffer but zero declared capacity, _wcsupr_s returns 22 and sets errno to 22 in both systems. Windows cleared the first unit in the test buffer. Engacer did not write outside the declared capacity. This divergence is retained and documented. All 670 mutations distinguished. No 1117 observed.
