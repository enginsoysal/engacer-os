# X36.11 — complete static import pass on the original XUL image

Independent QEMU development boot 9e127c2b59140a93aa533628838adb09 from c6eb1113f191ada38fe77bf20fbc1a5fe753470b. The executable and original companions were placed on an isolated guest disk. Run python -B isolated/verify.py. See isolated/README.md for independent PE table extraction and comparison, and isolated/matched.json for individual names and slot indices.

Of 1,793 primary imports across 33 descriptors in xul.dll, 114 were missing and 120 mapped to explicit on-call refusal paths. The other 1,559 slots were bound, not functionally certified. Across six modules there were 314 refusals including 200 deferred. Delay imports and runtime lookups are outside those totals. 49 mutated observations rejected. Exit 1, no observed 1117. Installation and browser execution remain open.
