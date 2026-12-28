# X36.11 native MSI staged activation trials on installed development disks

## Method and boundaries

Each case starts from its own hash-checked copy of the same installed donor (base.json and pin.json refer to that donor only). The host supplies the original, unmodified win64/en-US MSI to Downloads. Before boot the harness copies the development EFI partition, updates the paired installation record IDs and CRCs and replaces three runtime files on each stopped clone. native.json identifies the exact development source and artifacts. No ISO is built or booted in this test. This is not a test of installation or upgrading the operating system.

The guest opens each MSI from Files with a double click. The worker text is recorded separately from serial in observation.json. Stage copies an embedded file. The harness stops the VM briefly and reads the disk to compare the actual bytes with the original Binary.WrappedExe. Only then does it click Run using the ordinary pointer on control 12017. A recorded button click alone cannot demonstrate that the installer ran.

The QMP observer checks CS and instruction pointer on CPU 0. If it sees selector 003b it pauses the guest, rechecks the context, and if still in that selector captures the image's memory permissions and translation entries. Sampling can miss transient execution. QMP observations describe only the instants sampled. Imports are distinct from calls. No browser installation or working browser is asserted. The 1117 check covers the supplied serial logs, notices and worker text only.

## Independent observations

Both installed-disk trials use exactly the ESP and runtime files from the paired BSTR tests (prior.json). The original vendor filenames are preserved. The verifier checks every filtered sample against the PE entry and separately requires one guest launch and one matching dispatch. The recorded code segment is 003b, CS32, CPL 3. Firefox enters at 0x434fa0, Thunderbird at 0x443010. The filter derives the addresses independently from PE ImageBase plus AddressOfEntryPoint.

The private process paths match the two distinct ProductCodes. Both logs show LoadLibraryA, seventy-seven GetProcAddress dispatches, another LoadLibraryA, thirty further GetProcAddress dispatches and two successful VirtualProtect calls over [0x400000, 0x401000). Both reach SetDefaultDllDirectories, SetDllDirectoryW, GetVersionExA, GetCommandLineW, GetModuleFileNameW and CreateFileW. The Firefox run records 41 ReadFile and 131663 memcmp calls. Thunderbird records 56 and 191059 respectively. These counts do not identify the bytes returned by ReadFile.

Each helper calls GlobalMemoryStatusEx. Both helpers dispatch SysAllocStringLen and SysStringLen, then report a missing OLEAUT32 ordinal 9 (VariantClear in the local x86 and x64 Windows exports), call GetLastError, RaiseException and _XcptFilter and exit with 0xc06d007f. Both jobs fail with no registration or installed application. Both original MSI files are unchanged after the attempt. A generation reservation and empty installer stage directory remain. No 1117 signature was detected. These results cover native startup and the observed failures. Neither application was installed or opened.

Each cpu.json is a filtered record with the hash of the local QEMU log. CPU traces omit other register values. To repeat the measurement in a scratch copy after running watch.py, run python -B summarize.py ../dev36 --save from the source checkout with the appropriate path to the script. Full register logs are deliberately excluded.

## Replay

Run python -B verify.py here. It checks the stored records and rejects in-memory alterations to worker output, package hash, Run control, 1117 status, section flags, staged stream hash, launch, seal, permission mask, first API, exit, privilege level, CPU entry, missing symbol and code segment. Check SHA256SUMS separately for the original file set. No test can authenticate historical execution solely from its own exported records.

For independent input replay use Windows, Python 3.12 with msilib, and 7-Zip. Supply both original packages as firefox.msi and thunderbird.msi in INPUT. Run python -B checksource.py INPUT. It compares both digest algorithms with the archived vendor records, queries the original MSI read-only and independently decodes the PE table from the decompressed Binary stream. vendor.ps1 INPUT\firefox.msi firefox and its Thunderbird equivalent check local Authenticode and the stored supplier digests in a disposable copy. No new download or refresh of the historical checksum lists is claimed.

For a new guest trial use the repository at native.json source, its build dependencies, tests/m14 QEMU tools and a separate writable copy of these scripts. From the repository root add tools/build to PYTHONPATH. devkernel-long.py stops at development EFI packaging. watch.py records the build and launches trial.py for each case. Its relative paths expect ../bstr36build.log, ../dev36/esp.bin, ../../x15 and ../../x367/qa/base (including the local disk locator and donor snapshot). Use fresh output directories. The donor disk and vendor binaries are excluded from this kit. A newly installed donor would need its own baseline hash and generation metadata.

The harness allows up to 120 polls at 50 ms intervals for Run control 12017 before an ordinary pointer click. The replay expands each PE32_REPEAT36 record after checking the matching process, name and eight earlier dispatches. Only flushed records are countable. A repeated run at an unexpected exit could be incomplete. The replay checks the complete expanded traces and reruns the checks without repetitive memcmp records before using that reduced form in altered-log controls.

prior_dispatch.json refers to the previous memory-status build 341f8be89e6eac0396e39de073e5296700df8695. For comparison, use the former guest.log with LF line endings, verify the raw SHA-256, expand repeat records with the same procedure and hash the ordered list of UTF-8 API names joined by LF without a final newline through the final LoadLibraryA of that earlier trial. The actual new traces must match the prefix hash and also dispatch the BSTR calls.
