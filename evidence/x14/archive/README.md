# X14B — Extraction in the original 7-Zip x64 file manager

## Reproduce

From the exact Engacer OS source checkout, use Python 3.12 on Windows x64 with the locked desktop requirements, the pinned LLVM tools, QEMU, OVMF and the build's ELF files, maps and dist manifest. Copy this directory to a writable test directory outside the checkout. Install the matching ISO to a new disposable disk using the base helper described in the parent replay guide. Run the following from the source checkout. Replace the paths with your own.

    python -B C:/temp/archive/run.py C:/temp/base fresh
    python -B C:/temp/archive/verify.py C:/temp/archive/fresh

A third argument after fresh can supply the decimal seed from cases.json. Use an unused output name. No Python optimization flags. Each trial creates a sparse disk clone under the test directory. Do not attach real disks.

For an offline consistency check run the following in the archived evidence directory.

    python -B verify.py .

The verifier reads recorded files. A live QEMU run is required for independent reproduction.

## Scope of the test

The runner hashes the release ISO, identifies the matching installed disk by SHA-256, copies it and verifies the copy. A host helper puts the original pinned third_party/7zip/7z2606-x64.msi into Downloads while the guest is stopped. In the first QEMU boot, a double-click in Files opens Windows Apps. The runner confirms installation and checks the installed files with the host's read-only Windows MSI database reader and CAB extraction. It compares all selected payload paths, sizes and SHA-256 digests with files read directly from the stopped guest volume.

The host then adds four ZIP inputs to Documents on the halted guest. Each case cold-boots from disk without an ISO or network access. The runner opens the installed 7zFM.exe from Windows Apps and uses QEMU keyboard and mouse controls to select an archive in Documents, click Extract and confirm the default destination. It checks the child process exit and captures the original Windows application output, visible windows and a screen image. QEMU is stopped with the parent file manager still present. Normal parent exit is outside this test.

- Store and Deflate contain randomized text and binary data, a subdirectory and the same leaf name in two directories. The runner uses Python zipfile to decompress every member independently. It reads the stopped disk with the standalone Python catalog and checksum reader and compares every output path and byte. The exported directory contains guest output. File times, permissions and files outside the recorded roots are outside the comparison.
- CRC flips one bit of the first Store payload while preserving the original checksum. Python identifies readme.txt as corrupt. Check crc-message.png, crc.log and crc-differences.json. The extracted files are retained even on an error. File presence cannot establish success.
- Broken keeps just ten initial bytes. Inspect broken.txt, broken.log and cross-check.json separately. A failed child due to missing C++ exception dispatch is a runtime failure, even if the destination stays empty. This case does not count as a successful extraction or a graceful rejection.

## Separate runtime finding

The truncated input triggered an unsupported C++ language handler in 7zG.exe. The child exited with code 1, the file manager remained visible, and the Documents tree stayed unchanged. The two valid inputs exited successfully despite the missing optional GetActiveProcessorCount export reported in the application output. The CRC case exited with code 2 and left the damaged readme.txt behind along with four intact files. Discard output following a failed extraction.

The tests use the same release's host harness and existing generic coordinate helpers. The independent Python reader validates outputs. The monitor flags 1117, hexadecimal 0x45d status and controller quarantine. The verifier checks the disk hashes, GUI selections, executable paths, mapped fingerprints, child outcomes, snapshots, exported bytes and five deliberately altered observations. These checks cover consistency only. Local paths in QEMU arguments are replaced by TEST_ROOT. Guest disk images and installed program binaries are omitted.

