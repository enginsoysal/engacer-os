# X36.11 · FormatMessageA and FormatMessageW

Two independent Windows ABI probes dynamically resolve FormatMessageA, FormatMessageW and LocalFree. Each reports the result of CreateFileW on a file whose absence is checked on the actual disk. It passes the resulting Win32 error to each formatter. The peer verifier checks the full English text as bytes and UTF-16LE including CR, LF and NUL, buffer guards, the reported length and five error paths. A missing export must fail independently.

There are twelve calls per function per process. Cases include error 2 from the real missing file, messages 0, 5, 6 and 87, explicit and default language selection, ignore-inserts, exact fit, a buffer one unit too short, a missing resource in both buffer modes, an unsupported language and an unsupported source format. Caller-provided and allocated outputs are checked separately. For allocated output, the guest records a guarded pointer, copies back the actual message, writes and checks the requested remaining capacity when larger than the text, and releases the allocation with LocalFree. The extra space in the grow case is chosen by a random challenge document. The test makes no claim about arbitrary message IDs, language packs, argument formatting or module resources.

Only failure paths check the last-error value. A successful process exit by itself establishes only that a measurement report was written.

## Procedure

These are installed donor clones, with the development ESP, three runtime files and paired build identifiers updated on the stopped guest disks. No release ISO is built or tested here. Each QEMU boot receives the package and challenge as user files. The harness opens the MSI from Files, clicks install, selects the app and runs it twice. It checks the raw files in the V6 volume during pauses and after QEMU exits. See native.json for hashes, base.json for the clean disk and pin.json for the donor build only.

Run python -B verify.py for replay. To rebuild both executables use python -B rebuild.py msg32 and python -B rebuild.py msg64 in a scratch directory with Windows CPython 3.12 AMD64, Clang, LLD and llvm-dlltool. To generate new MSIs use fixtures.py msg32 and fixtures.py msg64 with the same tools and 7-Zip. MSI identifiers will be different.

For new QEMU measurements use the source in native.json with its build dependencies, test tools and donor disk. Set PYTHONPATH to tools/build and run devkernel-long.py from the repository root with output in ../msg36build.log. This development build stops before ISO packaging. Run watch.py from the same repository root with ../dev36/esp.bin and ../../x367/qa/base containing the donor disk locator and hash. Developer clone locations must be unused. Disk images, generated MSI files and local build tools are not in the public kit.
