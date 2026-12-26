# X30 independent QEMU test of private machine registry views

## Scope and method

This test uses two purpose-built Windows x64 MSI packages. Each contains one x86 executable, one x64 executable and two Registry table rows with the same key and value name. The host seeds only the two installers in Downloads on a stopped copy of a clean guest disk. Both packages are installed in the guest by double-clicking each MSI in Files and selecting Install in Windows Apps.

Both installers use HKLM\Software\Field\Branch. Meter sets Target and Remote sets Control. Each MSI supplies its own pair of independently generated 16-byte binary values through Narrow (component attributes 0) and Wide (256). The source code and executables contain none of those expected values. The test compares four reader outputs with the MSI inputs, with the private records exported from the paused guest disk and with console samples. Serial logs tie guest process identifiers and registered product identities to individual jobs.

All four starts after installation of the OS use only the installed disk. The first installs both packages. The second runs Meter x64 and x86. The third runs Remote x86 and x64. The fourth checks persistence. Each reader performs seven opens, in this order.

1. Default from HKLM.
2. Explicit 32-bit view from HKLM.
3. Explicit 64-bit view from HKLM.
4. Relative child of a 32-bit view, no override.
5. Relative child of a 64-bit view, no override.
6. Relative child of a 32-bit view, explicit 64-bit override.
7. Relative child of a 64-bit view, explicit 32-bit override.

Each open queries both names, attempts a write on the read handle, then closes the handle. Each program also asks for both view flags together and separately requests write access and creation in each view. Exit code zero alone means only that the reader wrote its observations. The verifier checks the status codes and returned bytes, as well as persistence. This covers the tested registry calls and MSI records. It does not establish general third-party software compatibility.

## Evidence and reproduction

Run python -B verify.py for offline review and 24 negative controls. Each altered recording includes a matching altered output digest in the first disk sample so a semantic mismatch must be detected. Other controls inject 1117 into a copy of the serial log, change a persisted byte, remove a cold-boot document hash and alter the media identifier. On Windows with Python 3.12 AMD64, the matching LLVM toolchain and 7-Zip, run python -B rebuild.py to reconstruct all four binaries from source, extract both cabinets, compare every payload byte and inspect Component and Registry table records. SHA256SUMS covers the QA directory except for itself.

For a new live run copy the Python files and probe.c to a new empty directory. From a checkout of the commit in pin.json with the M14LOCAL build under dist and the repository QEMU dependencies installed, run python -B PATH-TO/start.py. Then run verify.py and rebuild.py in the new directory. Inputs, product IDs, disk hashes and timings will differ. Preserve the fresh pin, fixture metadata, MSIs and observations together. The original guest disks and temporary local paths are excluded from this publication.
