# X36.10 native MSI review on two QEMU developer disks

Second measurement. Thunderbird has a section starting at 1024 while its declared SizeOfHeaders is 4096. The first test recorded a failure to classify this layout. This second trial checks the complete layout on both original MSIs. The expected SizeOfImage values derived independently from the PE binaries are 286720 for Firefox and 405504 for Thunderbird.

## Method and boundaries

Each case starts from its own hash-checked copy of the same installed donor (base.json and pin.json refer to that donor only). The host supplies the original, unmodified win64/en-US MSI to Downloads. Before boot the harness copies the development EFI partition, updates the paired installation record IDs and CRCs and replaces three runtime files on each stopped clone. native.json identifies the exact development source and artifacts. No ISO is built or booted in this test. This is not a test of installation or upgrading the operating system.

The guest opens each MSI from Files with a double click. The worker text is recorded separately from serial in observation.json. Where staging is offered, the harness selects Stage, reads the stopped disk to compare the actual bytes with the original Binary.WrappedExe, and removes the staged copy. It never requests execution. Each observation checks the absence of Run and Confirm, a registered product and an installed application. Generation reservations and empty staging directories may remain. No UI button does not itself establish a kernel-level refusal. Neither helper execution nor a browser installation was tested. The 1117 check covers the supplied serial logs, notices and worker text only.

## Replay

Run python -B verify.py here. It checks the stored records and rejects in-memory alterations to worker output, package hash, Run control, 1117 status, section flags and any staged stream hash. Check SHA256SUMS separately for the original file set. No test can authenticate historical execution solely from its own exported records.

For independent input replay use Windows, Python 3.12 with msilib, and 7-Zip. Supply both original packages as firefox.msi and thunderbird.msi in INPUT. Run python -B checksource.py INPUT. It compares both digest algorithms with the archived vendor records, queries the original MSI read-only and independently decodes the PE table from the decompressed Binary stream. vendor.ps1 INPUT\firefox.msi firefox and its Thunderbird equivalent check local Authenticode and the stored supplier digests in a disposable copy. No new download or refresh of the historical checksum lists is claimed.

For a new guest trial use the repository at native.json source, its build dependencies, tests/m14 QEMU tools and a separate writable copy of these scripts. From the repository root add tools/build to PYTHONPATH. devkernel.py stops at development EFI packaging. watch.py records the build and launches trial.py for each case. Its relative paths expect ../layout2build.log, ../dev36/esp.bin, ../../x15 and ../../x367/qa/base (including the local disk locator and donor snapshot). Use fresh output directories. The donor disk and vendor binaries are excluded from this kit. A newly installed donor would need its own baseline hash and generation metadata.

