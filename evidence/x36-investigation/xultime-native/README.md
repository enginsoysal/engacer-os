# X36.11 — native CRT calendar and wall clock

Development build bcb324fba2d9e798654c268dfb1ead6da890e7af, boot 25713b2ba3b9f2a2724a346e9d50ba64. Run python -B qa/verify.py. Independent AMD64 QEMU test with four time zones, US daylight transitions, conversion in both directions, CRT thread buffer and guest wall clock. 3650 fields matched. The initial checker accepted a corrupted lower time bound. Requiring a measurement interval of at most five seconds rejected all 389 mutations on the same captured data. No 1117 observed.

TZ supports three-letter names with numeric offsets and US seasonal rules. This is not a worldwide time-zone database or a browser execution result.
