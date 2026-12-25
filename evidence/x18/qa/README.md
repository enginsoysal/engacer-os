# X18 · Independent QEMU observation of consent-bound MSI staging

## Scope and tests

The ISO is installed from scratch once. Eight separately hashed clones then boot from their installed disks. The guest sees each package as Downloads/input.msi. The driver opens it by double-clicking in Files. A preview by itself must leave no helper and no generation reservation on disk. A successful stage must never count as a successful installation.

| Case | Expected external effect |
| --- | --- |
| firefox | Compare the first staged file with the exact original Mozilla Firefox Binary.WrappedExe stream and remove it. |
| thunderbird | Repeat with another original package, a different ProductCode and different bytes. |
| reboot | After a verified stage, quit QEMU without desktop cleanup. Clone and hash that disk, cold boot without any ISO, and check removal of the helper with the generation retained. |
| rereview | Stage Thunderbird, review again to revoke and clear the first stage, explicitly stage again at generation two, then remove. |
| swap | Review Firefox, attempt to rename the open source in Files with a replacement MSI present. Verify that Files refuses the first rename and that source bytes, candidate bytes and all other files are unchanged. |
| refuse | Review the original Firefox package, leave without giving permission and inspect the stopped disk. |
| none | A derived package has all four conditions false. There must be no staging offer. |
| seven | Stop at the ordinary 7-Zip MSI confirmation. No stage or installation. |

The two modified test inputs are unsigned negative controls. Never run or redistribute them. The replacement uses the same package length, ProductCode and helper as the original. Its directory argument and overall MSI digest differ. The rename lock prevents the replacement from reaching the broker through Files. This case does not claim to verify the broker after a completed source swap. See separate API-level tests.

## Independent observation

The input MSI table rows are read by Windows Installer. Host 7-Zip extracts the vendor streams independently of Engacer OS. A Python GPT and catalog reader checks both candidate metadata banks for a valid format and CRC, chooses the latest valid bank and verifies each regular file against its CRC. In each active observation QMP pauses the VM while this reader checks the image. No host disk writes occur during guest execution. All regular files have sizes and SHA-256 values recorded. The staged helper is also compared directly with the extracted reference bytes. The generation is read as a little-endian uint64. The final disk is inspected again after QEMU exits. The host records UI controls, visible state, worker text, screenshots, and serial output. The guest is not patched. A boot guide dismissal accounts for the changed first-boot setting.

This procedure covers the active disk catalog and final readback. It does not cover unallocated sectors or transient memory. A fresh review proves cleanup and a new generation. Direct replay of an old API token is outside this UI test. Check the separate token test. Neither Mozilla installer is executed. No general claim about 32-bit execution, a power loss during a write or physical hardware follows.

## Offline check

From the exported evidence folder run Python 3.12 without optimization.

    python -B verify.py

The checker compares observations to independent references, rejects deliberately corrupted observations and verifies SHA256SUMS. A local checksum list alone cannot authenticate a wholesale replacement. Compare the archive digest to the release. Read the included screenshots and logs.

## Live replay

Use the exact X18 source checkout with its corresponding ISO, manifest, maps, ELF files, desktop build requirements, QEMU, OVMF, LLVM and Python 3.12 on Windows x64. Inspect all scripts first. Copy the Python scripts and pin.json to an empty writable directory outside the repository. Supply original vendor packages named firefox.msi and thunderbird.msi in a separate directory. 7-Zip is expected at its standard Windows installation path. For a custom path pass that executable as the second fixtures.py argument and set QA_7ZIP to the same executable for run.py. Run from the source checkout. Never attach physical disks.

    python -B C:/temp/x18/media.py
    python -B C:/temp/x18/fixtures.py C:/temp/vendor
    python -B C:/temp/x18/run.py

The runner uses isolated two GiB disks. It never writes inside an active VM disk from the host. Review all failures. The generated inputs and clone hashes can differ across runs. Compare within each run using its own fixtures and observations. Exported evidence excludes disk images, host paths and vendor executables.
