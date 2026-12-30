# Independent AMD64 rounding, exponent and logarithm checks

A disposable Engacer development guest installs and launches a freestanding test executable using a synthetic MSI. It statically imports ceil, floor, ldexp, log10 and __setusermatherr from the math contract. No vendor application or release ISO is covered.

Run python -B oracle.py on Windows AMD64 to compare with the retained explicit C-locale UCRT reference. The first 64 rows store the result bits and errno for each of the four arithmetic functions, in the order above. Inputs cover signed zeros, decimal magnitudes, infinities, NaNs, signed integer exponent limits, ties into subnormals, complete underflow and overflow. For positive finite arguments to log10, the maximum permitted deviation is one ULP. Other fields require exact agreement.

The final five callback rows record returned value, errno, call count, event type, name code, both arguments and original result. Name 1 is ldexp, 2 is log10 and 3 denotes an unexpected name. The handler sets retval to 123.25 plus the event type, then returns 1. A final log10 domain error after removal tests restoration. The host UCRT applies the replacement result for the measured ldexp callbacks but keeps the original NaN or infinity for log10 while suppressing errno.

Run python -B verify.py for replay. It checks package identity, static imports, CPU entry, completed guest task and V6 report. Once the comparison passes, separate mutations alter the 554 measured fields by more than the tolerance, remove runtime identification, remove CPU evidence or inject a simulated 1117.

## Rejected observation

Run python -B rejected.py for this observation. Strict verify.py must fail only on two log10 return values after the registered handler replaced retval. Windows kept its negative quiet NaN and negative infinity. The guest returned the modified handler values. All callback fields and errno were equal. No other measured field differed.
