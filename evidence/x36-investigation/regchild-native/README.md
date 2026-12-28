# X36.11 · Child registry imports

Source 13c5841c0753e43f40e6d726fcd8571a2ad8b140, development ESP 310ac6cdf028cb1b7d80c82fd3b8ba42. Four QEMU boots. No observed 1117. No ISO.

[Guest observations](registry/README.md) cover RegEnumKeyW, RegEnumValueW, RegDeleteKeyW and RegDeleteValueW in x86 and x64. Two launches per architecture checked Unicode, 128 bytes of persistent data, short buffers, end of enumeration, access denial and reopening after deletion. QA rejected 188 altered reports and both false topologies. Host mutation checks detected 26 loader, 23 registry and 12 adapter changes. The adapter host test records arguments against simulated memory and registry responses.

[Child import diagnosis](vendor/README.md) uses the two original setup.exe files separately as private children. Missing sibling returned 2. Both real children stopped at ADVAPI32.dll AdjustTokenPrivileges twice each. The generic launch error 8 is misleading. QA rejected 32 altered reports and two false topologies. Neither setup reached its entry point. End-to-end MSI acceptance remains open. Replay with python -B registry/verify.py and python -B vendor/verify.py.
