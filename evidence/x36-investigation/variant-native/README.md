# X36.11 · Scalar VARIANT and BSTR lifetime

Source 3cda1de61336efeb50f93ae524aa9c157d8ee326, development ESP 0d7f4c646fdcd9561fe330a33e69e03e. Four QEMU development boots, no observed 1117. No ISO.

[Guest observations](variant/README.md) include all 106 measured values for each process against Windows. Clearing and copying, guards, self assignment, invalid tags, borrowed references and independent owned strings were exercised. Ownership of arrays, COM interfaces and records remains unsupported. 766 changed reports and two incorrect topologies rejected. The X25 and X26 simulated regressions rejected 21 and 26 mutations.

[Both original helpers](vendor/README.md) reached 115 function lookups and executed VariantClear. Firefox and Thunderbird issued 15 and 11 subsequent file creation calls respectively, with no WriteFile. Both then failed to load USER32.dll and terminated with 0xc06d007e. The preceding FormatMessageW may indicate an earlier failure. No installation. 38 altered records rejected. Replay with python -B variant/verify.py and python -B vendor/verify.py.
