# X36.11 — native rounding, exponent scaling and logarithms

Independent AMD64 QEMU boots on 4e107e07fd8a64ff95eb815abb83edc4f031b76c then 4803a25123e891851458031c3e24e611b77df6e4. No release image. No 1117 observed.

Run python rejected/rejected.py for the two original log10 callback mismatches and python qa/verify.py for the repeat with the same MSI. Windows allows a callback to suppress errno but keeps the domain or pole result of log10. ldexp accepts a replacement. The retest distinguished 557 mutations. The host test tests/m14/crtel36.py covered 6010 cases per operation with at most one ULP for finite logarithms, treating NaNs as equivalent.
