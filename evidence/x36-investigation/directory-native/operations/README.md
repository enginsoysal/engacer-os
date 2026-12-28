# X36.11 · Unicode directory and file operations

The Windows ABI probes dynamically resolve CreateDirectoryA, RemoveDirectoryA, MoveFileA, MoveFileExA and DeleteFileA. A narrow path contains a Turkish dotted capital I, a CJK character and a supplementary character. The program opens and writes four distinct 32-byte slices of a random challenge using wide paths. It first tries duplicate directory creation, removal of a nonempty directory, collisions without replacement, unsupported flags and invalid UTF-8. It reads both source and destination bytes before attempting an actual replacement. It also checks a normal move, a zero-flags move, a wide move, an attempted file deletion on a directory and an independent negative symbol lookup.

The harness checks all three resulting names and their exact contents on the guest volume after the first process exits. A new process reads them, tests nonempty directory removal again, deletes the files, removes the directory and checks absence through the wide API. The verifier checks the actual namespace after that process and again on the stopped volume. It rejects modified caller records and an injected spurious path. This trial covers files moved within one existing directory. It does not cover renaming an entire tree, concurrent open handles, a cold restart or transfer between volumes.

Only failure paths check the last-error value. A successful process exit by itself establishes only that a measurement report was written.

## Procedure

These are installed donor clones, with the development ESP, three runtime files and paired build identifiers updated on the stopped guest disks. No release ISO is built or tested here. Each QEMU boot receives the package and challenge as user files. The harness opens the MSI from Files, clicks install, selects the app and runs it twice. It checks the raw files in the V6 volume during pauses and after QEMU exits. See native.json for hashes, base.json for the clean disk and pin.json for the donor build only.

Run python -B verify.py for replay. To rebuild both executables use python -B rebuild.py dir32 and python -B rebuild.py dir64 in a scratch directory with Windows CPython 3.12 AMD64, Clang, LLD and llvm-dlltool. To generate new MSIs use fixtures.py dir32 and fixtures.py dir64 with the same tools and 7-Zip. MSI identifiers will be different.

For new QEMU measurements use the source in native.json with its build dependencies, test tools and donor disk. Set PYTHONPATH to tools/build and run devkernel-long.py from the repository root with output in ../dir36build.log. This development build stops before ISO packaging. Run watch.py from the same repository root with ../dev36/esp.bin and ../../x367/qa/base containing the donor disk locator and hash. Developer clone locations must be unused. Disk images, generated MSI files and local build tools are not in the public kit.
