# X36.11 — first compiled AMD64 system DLL

Source b60df81ec19824eb561003fdc6924b7df2e0c3fe, development ESP db97a1fc79832b58a8d5be9ffe7509b8. Two clean builds and the OS build produced the same 7680-byte ntdll.dll (SHA-256 699a91b6d1abea1cb369267070bd5273c53d622f7538f9ca9bd9dc113272fb9a). The full PE file is embedded in WINDOWS8.ELF. Five byte operations are compiled into the DLL. Other functions transfer to existing Engacer implementations via private imports. The ordinary PE loader maps sections and applies relocations and protection.

The independent program compared all 50 export addresses by name and ordinal, exercised three imports, and checked headers and text bytes from the guest. The address checks do not certify every API's behavior. See qa/README.md. Run python -B qa/verify.py for replay and 386 negative controls.

The isolated Windows Apps test verified 35 original PE files. The previous header fault disappeared. The next call failed on OpenProcessToken through the process API contract. Run python -B isolated/verify.py for the failed observation and 40 negative controls. No observed 1117. X36 remains open.
