# X36.11 · File end position

The Windows ABI probes dynamically resolve SetEndOfFile, SetFilePointer and GetFileSize. The first process writes four complete 128-byte files, closes each handle, then reopens and resizes each file at its current position. It checks the resulting size and current position before closing. A stale handle must fail with error 6. Both the first and second process use a read-only handle to try another resize (expected error 5) and then read the whole file.

The four cases cover truncation, extension past 4096 bytes, truncation to zero, and shrinking and re-extending on the same handle. The verifier derives sizes and contents from the random input, checks every returned byte and untouched buffer tail, and compares the files on the actual volume against those expectations. Extension must produce zero-filled regions in this profile. These tests make no claim about large files or resource exhaustion. The verifier rejects changed reports and an injected file. The caller returning zero only confirms it wrote a report.

## Procedure

These are installed donor clones, with the development ESP, three runtime files and paired build identifiers updated on the stopped guest disks. No release ISO is built or tested here. Each QEMU boot receives the package and challenge as user files. The harness opens the MSI from Files, clicks install, selects the app and runs it twice. It checks the raw files in the V6 volume during pauses and after QEMU exits. See native.json for hashes, base.json for the clean disk and pin.json for the donor build only.

Run python -B verify.py for replay. To rebuild both executables use python -B rebuild.py eof32 and python -B rebuild.py eof64 in a scratch directory with Windows CPython 3.12 AMD64, Clang, LLD and llvm-dlltool. To generate new MSIs use fixtures.py eof32 and fixtures.py eof64 with the same tools and 7-Zip. MSI identifiers will be different.

For new QEMU measurements use the source in native.json with its build dependencies, test tools and donor disk. Set PYTHONPATH to tools/build and run devkernel-long.py from the repository root with output in ../eof36build.log. This development build stops before ISO packaging. Run watch.py from the same repository root with ../dev36/esp.bin and ../../x367/qa/base containing the donor disk locator and hash. Developer clone locations must be unused. Disk images, generated MSI files and local build tools are not in the public kit.
