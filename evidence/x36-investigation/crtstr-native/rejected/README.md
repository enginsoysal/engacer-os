# Independent AMD64 C string checks

A disposable Engacer development guest installs an independent PE using its own synthetic MSI. It exercises thirteen statically linked string contract imports. No vendor application or release ISO is covered. Run python -B verify.py for replay. Windows x64 users can run python -B oracle.py to compare their UCRT with the retained reference. The reference explicitly sets the C locale and limits its invalid-parameter handler to the local thread.

The 670 report fields cover isxdigit from EOF through all byte values, sign-only comparison results, mixed case, high bytes, UTF-16 including a surrogate pair, wcspbrk offsets and misses, bounded lengths and exact copy outputs. Capacities zero through eight exercise truncation, terminator copying and padding. Every copy stores the returned-destination comparison and all ten buffer elements, including canaries. The final fourteen rows compare secure uppercase and concatenation with valid, short, unterminated and zero capacities, including return codes, errno and all UTF-16 units. The C-locale cases do not establish Unicode case folding or other locale support.

The verifier checks runtime and package identities, actual CPU entry and report bytes in V6. Negative checks separately mutate all 670 reported fields while recalculating the report hashes, then remove runtime or CPU evidence and inject a simulated 1117.

## Rejected observation

Run python -B rejected.py for this observation. Strict verify.py must fail for exactly one UTF-16 output unit. _wcsupr_s at capacity zero returned EINVAL and errno 22 on both systems. Windows cleared the first unit in the valid writable test array even though the supplied capacity was zero. Engacer preserved the initial value 97. No other measured field differed. The test only passes a writable test array in this case. It does not justify writing to an unknown location at zero capacity.
