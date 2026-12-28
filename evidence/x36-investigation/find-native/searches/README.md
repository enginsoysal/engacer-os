# X36.11 · File enumeration

The Windows ABI probes dynamically resolve FindFirstFileA/W, FindNextFileA/W and FindClose. A random input file determines the five file lengths and contents. The narrow wildcard scan-*.dat returns three names while a simultaneous wide scan-?.dat returns two. An extra file and an unmatched extension must be excluded. Exact A and W searches use a filename with Turkish, CJK and supplementary characters. A wide scan-*.dat independently repeats the three-result search. No enumeration order is assumed.

The verifier checks names, lengths, archive attributes, buffer bounds, distinct active handles, missing matches (2), exhaustion (18) and stale operations (6), including a stale close while another search is live. It compares all five actual V6 paths and contents at each checkpoint. The second process repeats the measurements on the first process's files. The verifier rejects changed reports and an injected file. This measures a selected wildcard profile, not all Windows wildcard behavior.

## Procedure

These are installed donor clones, with the development ESP, three runtime files and paired build identifiers updated on the stopped guest disks. No release ISO is built or tested here. Each QEMU boot receives the package and challenge as user files. The harness opens the MSI from Files, clicks install, selects the app and runs it twice. It checks the raw files in the V6 volume during pauses and after QEMU exits. See native.json for hashes, base.json for the clean disk and pin.json for the donor build only.

Run python -B verify.py for replay. To rebuild both executables use python -B rebuild.py find32 and python -B rebuild.py find64 in a scratch directory with Windows CPython 3.12 AMD64, Clang, LLD and llvm-dlltool. To generate new MSIs use fixtures.py find32 and fixtures.py find64 with the same tools and 7-Zip. MSI identifiers will be different.

For new QEMU measurements use the source in native.json with its build dependencies, test tools and donor disk. Set PYTHONPATH to tools/build and run devkernel-long.py from the repository root with output in ../find36build.log. This development build stops before ISO packaging. Run watch.py from the same repository root with ../dev36/esp.bin and ../../x367/qa/base containing the donor disk locator and hash. Developer clone locations must be unused. Disk images, generated MSI files and local build tools are not in the public kit.
