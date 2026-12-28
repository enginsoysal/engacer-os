# X36.11 · Native process creation and waits

Source b9001cf9c87cad617294c95f3daeb989928f0c7e, development ESP 79b0fec2b3e58ea2170af6787949168d. No ISO. No observed 1117 across eight measured boots including two rejected pairs.

[First failure](before/README.md) and [second failure](before2/README.md) preserve four failed i386 waits each. The native process handle overlapped anonymous events and the unconverted i386 token collided with sync objects. Run verify-failure.py in each to reproduce the rejection. Ordinary verify.py must fail there.

[Final guest runs](children/README.md) confirmed two launches in each of four ABI directions, actual child command lines, current directories, eight output files and exits and four mixed waits. 62 altered reports and two changed process trees rejected. The X27 host fixture separately detected 28 mutations including both historical tag errors. Only plain CreateProcessA options were exercised.

[Original helpers](vendor/README.md) stopped at MapViewOfFile on lookup 72. Both jobs ended with code 2, neither product registered. Another 30 altered records rejected. Replay with python -B children/verify.py and python -B vendor/verify.py.
