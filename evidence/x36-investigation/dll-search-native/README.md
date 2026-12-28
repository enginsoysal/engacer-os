# X36.11 · Process-local DLL search directories

Source 6865c4356902e16b7f2fa8660d3eda68d5c6d0a6, development ESP e92af2d015ed62e11e8462a00d6baed1. Four QEMU development boots, no observed 1117. No ISO.

[Guest observations](paths/README.md) include a two-component MSI with a sibling DLL and private plugin, actual returned values in 11 search configurations, invalid flags and process restart on both architectures. No implicit current-directory search is added. 220 changed reports and two incorrect topologies rejected. The X25 and X29 simulated hosts needed refreshed source includes, state layouts and precise mutation anchors. Their tests then detected 21 and 20 mutations respectively.

[Both original helpers](vendor/README.md) passed their previous failure and scanned data. They made 112 requests and did not resolve GlobalMemoryStatusEx. Both ultimately failed at OLEAUT32.dll with error 126 and exception 0xc06d007e. Neither installed. Reaching this branch does not demonstrate USER32 support. 36 altered records rejected. Replay with python -B paths/verify.py and python -B vendor/verify.py.
