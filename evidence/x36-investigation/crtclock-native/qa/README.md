# AMD64 guest clock checks

A synthetic MSI runs in a QEMU development guest. The caller collects three groups of observations, sleeping 1,400 milliseconds between groups. Each group records a tick count and FILETIME, _time64 with a null output and a populated output, the returned and stored values, another FILETIME and a final tick count.

The replay checks epoch conversion independently with integer arithmetic, ordering and progression. The process launch is bracketed by the host clock in seconds since the Unix epoch, with a three-second tolerance for initialization and rounding. GetSystemTimeAsFileTime and _time64 share a guest time source. The host interval is the separate UTC check. These tests make no precision guarantee.

Run python -B verify.py for replay. It checks package identity, static imports, machine entry, disk evidence and 27 mutations, including simulated storage error 1117.
