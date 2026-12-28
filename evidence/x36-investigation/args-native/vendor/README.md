# X36.11 native MSI staged activation trials on installed development disks

## Method and boundaries

Each case starts from its own hash-checked copy of the same installed donor (base.json and pin.json refer to that donor only). The host supplies the original, unmodified win64/en-US MSI to Downloads. Before boot the harness copies the development EFI partition, updates the paired installation record IDs and CRCs and replaces three runtime files on each stopped clone. native.json identifies the exact development source and artifacts. No ISO is built or booted in this test. This is not a test of installation or upgrading the operating system.

The guest opens each MSI from Files with a double click. The worker text is recorded separately from serial in observation.json. Stage copies an embedded file. The harness stops the VM briefly and reads the disk to compare the actual bytes with the original Binary.WrappedExe. Only then does it click Run using the ordinary pointer on control 12017. A recorded button click alone cannot demonstrate that the installer ran.

The QMP observer checks CS and instruction pointer on CPU 0. If it sees selector 003b it pauses the guest, rechecks the context, and if still in that selector captures the image's memory permissions and translation entries. Sampling can miss transient execution. QMP observations describe only the instants sampled. Imports are distinct from calls. No browser installation or working browser is asserted. The 1117 check covers the supplied serial logs, notices and worker text only.

## Independent observations

Both installed-disk trials use exactly the ESP and runtime files from the paired CRT argument tests (prior.json). The original vendor filenames are preserved. The verifier checks every filtered sample against the PE entry and separately requires one guest launch and one matching dispatch. The recorded code segment is 003b, CS32, CPL 3. Firefox enters at 0x434fa0, Thunderbird at 0x443010. The filter derives the addresses independently from PE ImageBase plus AddressOfEntryPoint.

The private process paths match the two distinct ProductCodes. Both logs show LoadLibraryA, seventy-seven GetProcAddress dispatches, another LoadLibraryA, twenty further GetProcAddress dispatches, a missing export reported as msvcrt.dll!_initterm and ExitProcess. No claim is made about the names looked up in the ninety-six earlier calls. The root process exits with 0. Both jobs fail with code 2 and no registration or installed application. Both original MSI files are unchanged after the attempt. A generation reservation and empty installer stage directory remain. No 1117 signature was detected. These results cover native startup and the next missing export. Neither application was installed or opened.

Each cpu.json is a filtered record with the hash of the local QEMU log. CPU traces omit other register values. To repeat the measurement in a scratch copy after running watch.py, run python -B summarize.py ../dev36 --save from the source checkout with the appropriate path to the script. Full register logs are deliberately excluded.

## Incomplete first Thunderbird attempt

The original watch.py and trial.py under incomplete were used for Firefox and the first Thunderbird attempt. The first Thunderbird stage snapshot showed control 12017. A subsequent immediate enumeration found no matching control, producing the retained ValueError before any Run click or PE entry. The reason for that transient discrepancy is unknown. That attempt does not count as a helper launch. Its stage screenshot, log, observation and error are preserved. A new clone (ag2thunderbird) repeats only Thunderbird, polling up to 120 times at 50 ms intervals for that same control before using the original pointer path. The current watch.py is for this retry. Both complete observations remain required.

## Replay

Run python -B verify.py here. It checks the stored records and rejects in-memory alterations to worker output, package hash, Run control, 1117 status, section flags, staged stream hash, launch, seal, permission mask, first API, exit, privilege level, CPU entry, missing symbol and code segment. Check SHA256SUMS separately for the original file set. No test can authenticate historical execution solely from its own exported records.

For independent input replay use Windows, Python 3.12 with msilib, and 7-Zip. Supply both original packages as firefox.msi and thunderbird.msi in INPUT. Run python -B checksource.py INPUT. It compares both digest algorithms with the archived vendor records, queries the original MSI read-only and independently decodes the PE table from the decompressed Binary stream. vendor.ps1 INPUT\firefox.msi firefox and its Thunderbird equivalent check local Authenticode and the stored supplier digests in a disposable copy. No new download or refresh of the historical checksum lists is claimed.

For a new guest trial use the repository at native.json source, its build dependencies, tests/m14 QEMU tools and a separate writable copy of these scripts. From the repository root add tools/build to PYTHONPATH. devkernel-long.py stops at development EFI packaging. watch.py records the build and launches trial.py for each case. Its relative paths expect ../args36build.log, ../dev36/esp.bin, ../../x15 and ../../x367/qa/base (including the local disk locator and donor snapshot). Use fresh output directories. The donor disk and vendor binaries are excluded from this kit. A newly installed donor would need its own baseline hash and generation metadata.
