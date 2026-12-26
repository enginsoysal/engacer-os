# X27 independent mixed-process test

## What the probes measure

This is a functional test using four small purpose-built Windows console programs compiled after the ISO was built. There is no vendor installer or claim about arbitrary third-party applications. A single QA MSI contains both parents and both children. No probe uses Engacer-specific calls. The installation and launches use the standard guest interfaces.

Each parent calls CreateProcessW with a null application name and a writable command line containing a quoted executable name with a space, a quoted argument with spaces and a random token, an empty argument and a trailing word. Each parent supplies a distinct working directory with a space in its name. The child records its own pointer width, PID, GetCommandLineW and GetCurrentDirectoryW values. It opens seed.dat by relative path, copies its 16 bytes into the record, writes child.bin by relative path and exits with the first input byte. The parent directory has a decoy seed.dat containing only zeroes. The expected values are unavailable to the child at compile time. The test checks raw Windows command-line delivery. C runtime argv decoding is outside scope.

Each parent waits for completion, reads the process exit code and closes both handles. It then requests an absent executable with PROCESS_INFORMATION prefilled with nonzero values. The test requires failure with error 2, cleared output handles and IDs, and no extra child in the trace. The parent reports observed results to the console and writes a binary record. The independent Python verifier joins the two binary records with process creation and exit events from the serial trace. It also checks media identity, the original inputs, installation artifacts and post-boot persistence, and rejects observed I/O error 1117, quarantine, panic or process faults. This health check applies to the recorded interval only.

## Procedure

1. start.py checks the source commit, source hashes and build artifacts and records the ISO hash and kernel build ID. fixtures.py creates new tokens, product ID, challenge bytes and expected exit codes. The four programs are independently extracted from the MSI and compared with the compiler outputs.
2. base.py drives the normal ISO installation wizard on a fresh sparse 2 GiB test disk in QEMU with 512 MiB RAM. It checks the kernel build ID and the installed filesystem.
3. trial.py verifies a disk clone before staging the MSI and input files on the stopped guest volume. It starts fresh QEMU processes with the resulting disk and no ISO attached. Boot 1 installs the MSI via Files and launches the 64-bit parent via Windows Apps. Boot 2 launches the 32-bit parent. Boot 3 checks the persistence of both sets of records. Disk observations are made with the guest paused or stopped. The start and end offsets in trial/observation.json refer to the normalized serial log for that boot. The worker field contains the guest console output buffer.
4. verify.py evaluates the captured observations and tests the checker against altered copies in memory. rebuild.py recompiles the four programs and checks the PE formats and exact bytes against each extracted MSI payload.

## Reproduction

Run python -B verify.py for offline review. On Windows with Python 3.12 AMD64, the matching LLVM toolchain and 7-Zip, run python -B rebuild.py for the payload comparison. SHA256SUMS covers this directory except for itself.

For a new live run, copy the Python files and probe.c to a new empty directory. From a checkout of the commit in pin.json with the M14LOCAL build under dist and the repository QEMU dependencies installed, run python -B PATH-TO/start.py. Then run verify.py and rebuild.py in the new directory. Inputs, product IDs, disk hashes and timings will differ. Preserve the fresh pin, fixture metadata, MSI and observations together. The original guest disks and temporary local paths are excluded from this publication.
