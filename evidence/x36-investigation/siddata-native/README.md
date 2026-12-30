# X36.11 — native SID data across x86 and x64

The same validation, numeric serialization, conversions, comparison and copy code runs in both clients. i386 uses the guest LocalAlloc and LocalFree bridge. These 11 APIs process data only. They neither grant rights nor implement access tokens. Numeric SID strings with at least one subauthority are covered. Symbolic aliases and full platform parity are not claimed.

Independent QEMU verification on two developer builds. A (cdc2c0fb0abb249f65471c73f4b5d3089220f34b) failed the Windows string oracle. See rejected-A/results/rejected.py for nine wrong words in each report, isolated to hexadecimal case. The other kits under rejected-A are regression and vendor observations on that earlier build.

B (931deeee8b69c4b83f8edcc15d1176510e33a9bf) used diagmodule36.py, trimmed ESP e70621f64ce9e17e8ba79a03c1288b1902d1538f8f0a9d16624b3d0504c81bab, build 9348ce0e2598a00890bd4f750f35575e. Two processes per architecture matched all 640 words each. The SID tests rejected 2556 altered reports, the regression tests rejected 380. See each verify.py for replay. No 1117 observed. No ISO.

Both isolated setup children still returned 0xffffffff on each build. The outer job is a measurement harness. Its status cannot certify installation. Original helper import lists alone do not measure subsequent plugin imports.

The B module trace required separate controls for initial loader failures and the later WININET import. See vendor for the corrected measurement and its limits.
