# X36.11 · Mutable Windows process environment

Source e9f5bcdcfb14baa0b041caae3bcbd89f8b3a0a7a. Development ESP 62e6ed9c2454db6068b3985200787b6f076271256f16ed14aa62b92a4560fcab.

[Independent callers](environment) check case-insensitive lookup, Unicode values, short buffers, expansion, deletion, empty values, and child inheritance on i386 and AMD64. Eight processes participated. A child mutation did not change its parent. A second parent checked that the earlier process variable was absent. The checks rejected 2044 altered parent reports and 2048 child mutations. The i386 runtime snapshots a validated per-process block, also used for ANSI lookup and child creation. The initial CRT vector remains separate. The existing 16 KiB block and 64-entry limits remain. Full host locale, registry-derived defaults and unbounded environment support are not claimed.

[Process error mode regression](regression) and [original helper checks](vendor) use the same OS. All four isolated setup requests stopped before entry at KERNEL32.dll!CopyFileW. Six of 165 static bindings remain absent per helper. Neither browser was installed. No ISO. Run python -B verify.py inside each kit.

Six independent QEMU boots. No storage error 1117 observed.
