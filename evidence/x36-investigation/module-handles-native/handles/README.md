# X36.11 · Module handles

The Windows ABI probes import GetModuleHandleA and GetModuleHandleW from KERNEL32.DLL. Each compares the empty-name pointer result and executable basename and full path with the PE linker's __ImageBase. The built-in KERNEL32 handle must resolve GetCurrentProcessId, which is actually called. Before LoadLibraryA, marker.dll exists on disk but both lookups must fail. After a single explicit load, both encodings must resolve the loaded private library by basename, case variation, omitted suffix and absolute path. A different path with the same leaf must fail.

The probe gets marker36 from a borrowed handle and records the actual return value. After releasing the single owned reference, both lookups must fail, so the borrowed handles did not retain the DLL. The verifier checks 64-bit addresses (zero-extended on x86), last errors on failure, the file bytes and both program launches. Each process report includes 128 bytes from the random input file. A successful process exit by itself establishes only that the report was written.

## Procedure

These are installed donor clones, with the development ESP, three runtime files and paired build identifiers updated on the stopped guest disks. No release ISO is built or tested here. Each QEMU boot receives the package and challenge as user files. The harness opens the MSI from Files, clicks install, selects the app and runs it twice. It checks the raw files in the V6 volume during pauses and after QEMU exits. See native.json for hashes, base.json for the clean disk and pin.json for the donor build only.

Run python -B verify.py for replay. To rebuild both executables and DLLs use python -B rebuild.py mhd32 and python -B rebuild.py mhd64 in a scratch directory with Windows CPython 3.12 AMD64, Clang, LLD and llvm-dlltool. To generate new MSIs use fixtures.py mhd32 and fixtures.py mhd64 with the same tools and 7-Zip. MSI identifiers will be different.

For new QEMU measurements use the source in native.json with its build dependencies, test tools and donor disk. Set PYTHONPATH to tools/build and run devkernel-long.py from the repository root with output in ../mh36build.log. This development build stops before ISO packaging. Run watch.py from the same repository root with ../dev36/esp.bin and ../../x367/qa/base containing the donor disk locator and hash. Developer clone locations must be unused. Disk images, generated MSI files and local build tools are not in the public kit.
