# X36.11 · Borrowed module handles

Source 93507dbfa6c0675a21972cbaa0b9dd337a5ba35a, build 5340ad6a77431f9dd247682b359c5c50. Four development boots. No observed 1117, no ISO.

[Module probes](handles/README.md) measured 88 lookups in four processes. They used the executable base, loaded and unloaded private DLLs, wrong and correct full paths, case and suffix variants, a callable private export and a system provider returning the process ID. Borrowing a private handle did not keep its DLL loaded. 124 altered results rejected. Host regressions tests/m14/x25_host.py and tests/m14/x29_host.py passed with simulated inputs.

[Original MSI helpers](vendor/README.md) reached 31 lookups. Both stopped at SetCurrentDirectoryW, job code 2, no registration. Another 30 altered records rejected. Replay here with python -B handles/verify.py and python -B vendor/verify.py.
