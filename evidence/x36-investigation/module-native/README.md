# X36.11 · Native module filenames

Source 4d8497e20ceeca62765938a26a124c9d39969792, build 247b478efa3b3201d6fbcf8813c167f7. Four QEMU development boots, no observed 1117. No ISO.

[Module probes](paths/README.md) measured 96 results on x86 and x64. Both used the actual executable and a private DLL. The first x86 expectation used the x64 Program Files directory. The reviewer corrected the oracle against the MSI directory contract and replayed the unchanged results. Logical builtin provider names were not tested as physical files. The verifier rejected 250 altered reports. The isolated buffer test (python -B tests/m14/x36_modname.py) ran 7154 cases and caught seven mutations. The X26 simulated regression also passed.

[Original helpers](vendor/README.md) reached 13 GetProcAddress calls, then stopped at kernel32.dll!LocalFree. Job code 2, no registration. An initial harness prefix error occurred before boot. Fresh clones were used for the reported runs. Thirty changed records rejected. Run python -B paths/verify.py and python -B vendor/verify.py here to replay the checks.
