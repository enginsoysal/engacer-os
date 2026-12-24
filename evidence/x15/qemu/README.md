# X15 · QEMU installer observations

The probe tests how the released X14 desktop responds to a double-click in Files. A refusal is the observed result. This test never asks the verifier to credit a successful installation or a working application.

## Offline check

Run Python 3.12 from an ordinary directory. No guest or Windows package is needed to check the retained records.

    python -B verify.py

The checker compares the base, disk clone proof, installer hash before and after the run, guest path list, selected path, UI notice, worker output and serial events. Eight deliberately altered observations per MSI must fail. These include injecting storage error 1117, adding a product file and fabricating a second process launch. SHA256SUMS covers the evidence and scripts. Compare the screenshots with the observations by eye. The offline check cannot authenticate the provenance of a full replacement bundle or replay QEMU.

## Live replay

Use the X14 source build with its matching ISO, manifest, maps, ELF files, QEMU, OVMF, LLVM and desktop test dependencies on Windows x64. Inspect the scripts and use disposable disks. Copy base.py and trial.py to a new empty directory outside the source checkout. Start the commands from the source checkout, substituting paths to the original MSIs and the copied scripts.

    python -B C:/temp/x15/base.py
    python -B C:/temp/x15/trial.py C:/temp/firefox.msi 6dc28633cbd77cb1d044f339185cd467dda39397e4bcca942bfb0ddb2360c681 firefox
    python -B C:/temp/x15/trial.py C:/temp/thunderbird.msi c65166a95d33b6e8b677f15ab94aebe4c57e50ef3c87ae200e3833a74a33d7fb thunderbird
    python -B C:/temp/x15/compare.py

The base installer writes a new 2 GiB sparse disk whose initial SHA-256 matches two GiB of zeroes. Each trial works on a fresh hashed clone. The only staged input is one original MSI copied to Downloads/input.msi while the guest is off. Boot from disk without the ISO. Files receives QEMU pointer input. The guest supplies the error text. No private guest state is changed by the observer while the VM runs.

The stopped-disk catalog reader is independent of the guest installer. It checks paths and the exact MSI bytes. After the runs, compare.py also hashed each existing regular file on the original base and the stopped trial disks. Only /System/Settings/firstboot11-Owner.bin changed in each trial. The first-boot guide was dismissed in both. The catalog advanced one generation after staging. This check covers the active catalog, excluding raw disk sectors and transient memory. Host paths, disks and vendor packages are omitted from this bundle. The helper's allocated_bytes field is filesystem bookkeeping and is not used to verify disk contents.

For a new run compare observations to the original evidence. Independent installations can have different disk hashes. Check source and clone within each run. Do not copy the recorded base.json into a fresh trial.

