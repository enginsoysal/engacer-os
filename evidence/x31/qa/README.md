# X31 independent QEMU test of two PE32 setup programs

## Scope

These are purpose-built freestanding Windows programs. This test exercises existing installer actions through Windows Apps. It does not establish support for arbitrary third-party installer engines. The only files introduced on the stopped clone of the clean installed disk are a.exe and b.exe in Downloads. The production OS, ISO, installed executables and registry records are not modified by the host. A fresh copy of the clean disk is used for the test. The host samples the guest catalog while QEMU is stopped and checks the volume table CRC and individual file CRCs.

## Sequence

1. Install the pinned ISO to an empty sparse disk in QEMU. Hash the resulting disk and compare it with a separate clone. Build two i386 installers with distinct random 16-byte values and the same embedded x64 console program. The expected values are absent from the console program.
2. Start the installed system without ISO. Select a.exe in Downloads in Windows Apps, review it and confirm setup. Its code writes the embedded x64 executable to C:\Demo.exe and stores the challenge under HKCU\Software\Field as the binary value Data. It starts C:\Demo.exe --stage and waits for completion. Demo reads the registry and records its pointer width, PID, mode, input and response in C:\response.bin. It reverses the value bytes and XORs each with the low byte of 13 times the zero-based index plus its mode and PID. The parent records its own PID and the child's process, handle and exit information in C:\parent.bin.
3. Before setup returns, inspect the pending private files and decoded registry records. Compare these with the published files. Derive the product identifier from the installation source and profile. Derive the setup directory from that identifier, generation, profile and source. Independently hash the staged tree in catalog order. Check the transaction header, setup receipt and exact cached source.
4. Review and confirm b.exe. This second installer performs the same operations with its own value. After the staged writes and child exit, cancel it using the Windows Apps control during the parent wait. Require status 1223 and verify that the entire second product root is absent. Both parents use a timed event wait to allow disk observation. The second parent has a longer wait to accommodate cancellation.
5. On a new disk-only boot select the first registered product, navigate to the published Demo.exe and run it without the stage argument. Check the new guest-written Documents/result.bin, console output and process identity. Start once more without ISO and check the published files, registry, persisted result and absence of the canceled product.

## Replay

Run python -B verify.py for offline verification and 22 negative controls. These change copies of evidence in memory. For modified file bytes the controls also change their catalog hash to test the semantic checks. On Windows with clang, llvm-dlltool and lld-link on PATH, run python -B rebuild.py to reconstruct and compare both installer programs and the embedded program byte for byte.

For a new run copy the Python files and probe.c to an empty directory. From a checkout at the pinned commit with its M14LOCAL candidate under dist and QEMU dependencies available, run python -B PATH-TO/start.py. Run verify.py, rebuild.py and media.py after completion from the checkout. The random values, product identities and hashes will differ. Preserve the fresh pin, fixture metadata, executables, observations and serial logs together. Disk images and private host paths are excluded from this publication.
