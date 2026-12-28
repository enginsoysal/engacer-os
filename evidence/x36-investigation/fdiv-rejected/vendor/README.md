# Failed QEMU trials: kernel double fault in both runs

No helper launch, installation or clean rollback is established here. On both trials an ordinary Run click after successful staging was followed by exception 8, error 0, RIP 0x218e36 and CR2 0xffff800000000ff8, then loss of QMP connectivity. No helper entrypoint was sampled. Both CPU files summarize empty filtered captures. No missing symbol was observed. No 1117 signature occurred before the panic. irq.json records the block_irq symbol and instruction at the saved RIP from the matching kernel.map and KERNEL.ELF. These identify an observed location, not the underlying cause.

## Method and boundaries

Each case starts from its own hash-checked copy of the same installed donor (base.json and pin.json refer to that donor only). The host supplies the original, unmodified win64/en-US MSI to Downloads. Before boot the harness copies the development EFI partition, updates the paired installation record IDs and CRCs and replaces three runtime files on each stopped clone. native.json identifies the exact development source and artifacts. No ISO is built or booted in this test. This is not a test of installation or upgrading the operating system.

The guest opens each MSI from Files with a double click. The worker text is recorded separately from serial in observation.json. Stage copies an embedded file. The harness stops the VM briefly and reads the disk to compare the actual bytes with the original Binary.WrappedExe. Only then does it click Run using the ordinary pointer on control 12017. A recorded button click alone cannot demonstrate that the installer ran.

The QMP observer checks CS and instruction pointer on CPU 0. If it sees selector 003b it pauses the guest, rechecks the context, and if still in that selector captures the image's memory permissions and translation entries. Sampling can miss transient execution. QMP observations describe only the instants sampled. Imports are distinct from calls. No browser installation or working browser is asserted. The 1117 check covers the supplied serial logs, notices and worker text only.

## Independent observations

As in the other trials the verifier locates Run using its unique pre-click log suffix. Absolute offsets can differ after the harness filters the serial output.

The two trials used the same build and runtime as the FDIV conformance probes. These failures are independent observations. Run python -B verify.py to check preserved evidence and reject 30 alterations. Success of this verifier means that both failure records match their inputs. It does not indicate a successful OS trial.

For independent input replay use Windows, Python 3.12 with msilib, and 7-Zip. Supply both original packages as firefox.msi and thunderbird.msi in INPUT. Run python -B checksource.py INPUT. It compares both digest algorithms with the archived vendor records, queries the original MSI read-only and independently decodes the PE table from the decompressed Binary stream. vendor.ps1 INPUT\firefox.msi firefox and its Thunderbird equivalent check local Authenticode and the stored supplier digests in a disposable copy. No new download or refresh of the historical checksum lists is claimed.

For a new guest trial use the repository at native.json source, its build dependencies, tests/m14 QEMU tools and a separate writable copy of these scripts. From the repository root add tools/build to PYTHONPATH. devkernel-long.py stops at development EFI packaging. watch.py records the build and launches trial.py for each case. Its relative paths expect ../fdiv36build.log, ../dev36/esp.bin, ../../x15 and ../../x367/qa/base (including the local disk locator and donor snapshot). Use fresh output directories. The donor disk and vendor binaries are excluded from this kit. A newly installed donor would need its own baseline hash and generation metadata.
