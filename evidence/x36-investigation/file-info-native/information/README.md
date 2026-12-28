# X36.11 · File information by handle

Each guest probe creates two files of different lengths, sets six distinct input-derived FILETIME values and applies different attributes. The harness independently parses the CRC-valid V6 catalog, counts every 280-byte entry including holes, and records the one-based live slots and both raw entries. It also reads the protected records to verify the native owner, paths, times and attributes. The volume format has no serial number. This limited profile returns zero in that field. The catalog slot identifies the current file while live. It is not a permanent ID after deletion and reuse.

The verifier compares all 52 bytes with the individual fields, two independent live handles to one file and a third handle to a different file. It checks stale handles, an unknown handle, a null output and a still-live handle after closing its peer. It verifies all four files' views across x86 and x64, each in two processes, including output guards and unchanged bytes. Tests use small files on one volume. The negative controls alter fields, guards and QEMU topology.

QEMU also records each fixed-base PE entry via an instruction-address filter computed from the independently built image. cpu.json contains the code segment and address in user mode. Full register state stays local. Run summarize.py ../dev36 --save after a new local trial to prepare these filtered records. The verifier rejects changed reports and an altered CPU topology. Process exit only establishes that the report was written.

## Procedure

These are installed donor clones, with the development ESP, three runtime files and paired build identifiers updated on the stopped guest disks. No release ISO is built or tested here. Each QEMU boot receives the package and challenge as user files. The harness opens the MSI from Files, clicks install, selects the app and runs it twice. It checks the raw files in the V6 volume during pauses and after QEMU exits. See native.json for hashes, base.json for the clean disk and pin.json for the donor build only.

Run python -B verify.py for replay. To rebuild both executables use python -B rebuild.py inf32 and python -B rebuild.py inf64 in a scratch directory with Windows CPython 3.12 AMD64, Clang, LLD and llvm-dlltool. To generate new MSIs use fixtures.py inf32 and fixtures.py inf64 with the same tools and 7-Zip. MSI identifiers will be different.

For new QEMU measurements use the source in native.json with its build dependencies, test tools and donor disk. Set PYTHONPATH to tools/build and run devkernel-long.py from the repository root with output in ../finfo36build.log. This development build stops before ISO packaging. Run watch.py from the same repository root with ../dev36/esp.bin and ../../x367/qa/base containing the donor disk locator and hash. Developer clone locations must be unused. Disk images, generated MSI files and local build tools are not in the public kit.
