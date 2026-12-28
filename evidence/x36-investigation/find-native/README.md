# X36.11 · File searches

Source 73bf17e4c8180fb3aa4ba03bf9e7872024fbe96f, build c7ab8a453b91eb833bf1d8f53f1dcd74. Four development boots. No observed 1117. No ISO.

[Independent observations](searches/README.md) include 104 calls on x86 and x64, two concurrent cursors, Unicode filenames, exact matches, wildcards, disk sizes and stale handles. The common V6 iterator applies the same private path filtering to both architectures. Existing wildcard semantics apply. The verifier rejected 350 altered results. The supporting tests/m14/find143_host.py compared the matcher with an independent reference for 10,000 random cases, 9 explicit cases and 10 malformed inputs.

[Original helpers](vendor/README.md) reached 53 lookups and stopped at SetEndOfFile, job code 2, no registration. Another 30 altered records rejected. Replay here with python -B searches/verify.py and python -B vendor/verify.py.
