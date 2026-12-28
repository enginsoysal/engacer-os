# X36.11 · Module filenames on PE32 and PE32+

## Independent caller

The freestanding probes use Windows ABI imports only. They are built from the same probe.c with Clang and LLD. Each package includes a real private marker.dll with an exported function. The caller invokes that function before checking the live module handle and unloads the library before checking that the old handle fails. The explicitly named executable comes from __ImageBase. The executable alias is derived by the verifier from the MSI destination, not returned by the guest. The filename test here covers ASCII names.

The caller saves 24 records per process, twelve per A/W function. The same program is run twice from Windows Apps. Each record captures the return value, thread error, module address low 32 bits, capacity, text and surrounding bytes. The verifier checks the complete contents, including a terminator at truncation, untouched bytes before and after the allowed write, invalid and interior module handles, zero capacity, and an exact-capacity call both including and excluding the terminator. It checks errors 122 and 126 in this profile. A separate 128-byte value in challenge.bin binds the report to these disk inputs. The caller returning zero only means the report was written.

## Procedure

These are installed donor clones, with the development ESP, three runtime files and paired build identifiers updated on the stopped guest disks. No release ISO is built or tested here. Each QEMU boot receives the package and challenge as user files. The harness opens the MSI from Files, clicks install, selects the app and runs it twice. It checks the raw files in the V6 volume during pauses and after QEMU exits. See native.json for hashes, base.json for the clean disk and pin.json for the donor build only.

Run python -B verify.py for replay. To rebuild both executables and DLLs use python -B rebuild.py mod32 and python -B rebuild.py mod64 in a scratch directory with Windows CPython 3.12 AMD64, Clang, LLD and llvm-dlltool. To generate new MSIs use fixtures.py mod32 and fixtures.py mod64 with the same tools and 7-Zip. MSI identifiers will be different.

For new QEMU measurements use the source in native.json with its build dependencies, test tools and donor disk. Set PYTHONPATH to tools/build and run devkernel-long.py from the repository root with output in ../mod36build.log. This development build stops before ISO packaging. Run watch.py from the same repository root with ../dev36/esp.bin and ../../x367/qa/base containing the donor disk locator and hash. Developer clone locations must be unused. Disk images, generated MSI files and local build tools are not in the public kit.
