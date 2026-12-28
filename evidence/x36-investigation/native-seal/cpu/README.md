# X36.10 native MSI staged activation trials on installed development disks

## Method and boundaries

Each case starts from its own hash-checked copy of the same installed donor (base.json and pin.json refer to that donor only). The host supplies the original, unmodified win64/en-US MSI to Downloads. Before boot the harness copies the development EFI partition, updates the paired installation record IDs and CRCs and replaces three runtime files on each stopped clone. native.json identifies the exact development source and artifacts. No ISO is built or booted in this test. This is not a test of installation or upgrading the operating system.

The guest opens each MSI from Files with a double click. The worker text is recorded separately from serial in observation.json. Stage copies an embedded file. The harness stops the VM briefly and reads the disk to compare the actual bytes with the original Binary.WrappedExe. Only then does it click Run using the ordinary pointer on control 12017. A recorded button click alone cannot demonstrate that the installer ran.

The QMP observer checks CS and instruction pointer on CPU 0. If it sees selector 003b it pauses the guest, rechecks the context, and if still in that selector captures the image's memory permissions and translation entries. Sampling can miss transient execution. QMP observations describe only the instants sampled. Imports are distinct from calls. No browser installation or working browser is asserted. The 1117 check covers the supplied serial logs, notices and worker text only.

## Observations

The affected packages both reach a private Installer.exe under their own MSI ProductCode. The log shows command 3 at CPL3 for each. The first seal IP agrees with the original preferred image base plus entry RVA. Firefox records two transitions and Thunderbird one, each represented by the permission mask changing from 0x8000000000000007 to 5. The first dispatch is LoadLibraryA, followed by GetProcAddress and ExitProcess. An API dispatch does not by itself establish the return value or requested export. Both root processes return 0 and the overall job fails with code 2. Neither creates an installed product. The desktop notice was empty after the attempt. The original MSIs remain byte-identical. An installation-generation record and empty staging directory remain. These observations contain no 1117 signature.

The live QMP poll obtained no CS 003b sample in either first run. The separate CPU trace run addresses that limitation. The serial boundary is located by its preceding 128 characters because the guest harness normalizes the full serial text before counting characters. The verifier checks the original log against that boundary. Actual kernel and runtime hashes were taken from the extended-timeout build. Test-script differences against the product commit are listed in native.json. The earlier failed compile produced no guest evidence.

## CPU trace replay

This second pair of fresh guest clones checks prior.json against native.json before launch. The reference guest disk hash is identical. QEMU records CPU entries filtered to six addresses per guest. The initial address is each embedded PE32 optional header's ImageBase plus AddressOfEntryPoint, independently replayable via checksource.py. For the other five addresses see include/engine/windows8.h W8_X86_BASE and kernel/windows8/pe32_apis1410.inc pe32_kernel1410 and pe32_install_thunks1410. The stub base is 0x40000000, stride 16. LoadLibraryA, GetProcAddress and ExitProcess use slots 47, 32 and 0, respectively. Offset 7 is the instruction immediately after the OS call, before the return to the caller.

Both traces record CS 003b, CS32, CPL 3 at their distinct original entry points, then LoadLibraryA, its nonzero return, GetProcAddress, its zero return and ExitProcess. This demonstrates that the lookup did not supply an export. No name or caller return address was captured. The observations do not cover the name requested, later API compatibility or a working installation.

The supplied cpu.json files are filtered records derived by summarize.py. They omit raw register values unrelated to the test and include the SHA-256 of each original local QEMU log. For an independent measurement run watch.py on fresh disks as below, then python -B summarize.py ../dev36 --save in a disposable copy. The raw traces are deliberately excluded. Hashes of newly captured traces may vary. QMP and the CPU trace are separate sources. Zero live QMP hits do not invalidate the six CPU trace records per application.

## Replay

Run python -B verify.py here. It checks the stored records and rejects in-memory alterations to worker output, package hash, Run control, 1117 status, section flags, staged stream hash, launch, seal, permission mask, first API and exit. Check SHA256SUMS separately for the original file set. No test can authenticate historical execution solely from its own exported records.

For independent input replay use Windows, Python 3.12 with msilib, and 7-Zip. Supply both original packages as firefox.msi and thunderbird.msi in INPUT. Run python -B checksource.py INPUT. It compares both digest algorithms with the archived vendor records, queries the original MSI read-only and independently decodes the PE table from the decompressed Binary stream. vendor.ps1 INPUT\firefox.msi firefox and its Thunderbird equivalent check local Authenticode and the stored supplier digests in a disposable copy. No new download or refresh of the historical checksum lists is claimed.

For a new guest trial use the repository at native.json source, its build dependencies, tests/m14 QEMU tools and a separate writable copy of these scripts. From the repository root add tools/build to PYTHONPATH. devkernel-long.py stops at development EFI packaging. watch.py records the build and launches trial.py for each case. Its relative paths expect ../seal2build.log, ../dev36/esp.bin, ../../x15 and ../../x367/qa/base (including the local disk locator and donor snapshot). Use fresh output directories. The donor disk and vendor binaries are excluded from this kit. A newly installed donor would need its own baseline hash and generation metadata.

