# X21 independent functional check

These two trials exercise ordinary child process startup. They do not perform the stack-fault trial. The X21 source commit, final ISO hash and kernel build ID are in pin.json. media.py checks the local candidate against its manifest, including committed input hashes, before a fresh run.

## What was measured

One 512 MiB QEMU machine installs from the exact ISO onto a new 2 GiB sparse disk. After the VM shuts down the tester checks that the installed file catalog contains no MSI and no installed Windows product. For each trial a separate clone is checked against the installed disk hash. With the clone stopped, the tester places one generated MSI in Downloads. The package is installed through the guest desktop with no ISO mounted. After a second cold boot of that clone the tester selects the installed parent.exe in Windows Apps. No debug writes, guest patches or injected API results are used.

Both packages have the same two i386 console helpers and different x64 parent executables, MSI identifiers and random seeds. The parent starts alpha.exe with the seed and beta.exe with the seed plus one. Helper binaries are independent of the seed. Each reads its command line, stack pointer, FS fields and process ID, computes an unsigned 32-bit value and writes one X line. The parent records B before creation, C for the returned process and thread IDs, E after waiting and reading the exit status, then Z after both children. The parent can finish even if child results are wrong. Its own zero exit alone proves nothing.

verify.py computes both functions separately with Python integers. It compares child output to the parent observations and kernel process events, tests TEB and stack bounds, and checks file hashes before and after the second boot. It also checks the five retained serial logs for storage error 1117, hexadecimal status 0x45d and quarantine markers. Absence of these markers is limited to this run. Offline mutations check that contradictory observations are rejected. They are not additional guest executions.

The observations contain guest output read through the project's UI test adapter. No physical PC, generic third-party application support, thread-local storage implementation, multi-threaded i386 workload or isolation guarantee follows from these trials.

## Recheck retained observations

Use Python 3.12 from this folder. Run:

    python -B verify.py

SHA256SUMS covers the supplied observations, inputs, scripts and screenshots. Authenticate the evidence archive separately against the published release digest. Local checksums alone do not authenticate an archive.

## Reproduce from the source checkout

Use the project's Windows x64 build and QEMU/OVMF environment. Copy the Python scripts, C sources, inputs directory, fixtures.json and pin.json to a new directory outside the checkout. Point $QA to that directory. Run from the exact source commit with matching dist output including the installed kernel map:

    python -B "$QA/run.py"
    python -B -c "import sys;sys.path.insert(0,sys.argv[1]);import verify;verify.main()" "$QA"

To choose fresh random values, run fixtures.py in that copy before run.py with Python 3.12 x64, LLVM and 7-Zip available. The optional first argument to fixtures.py specifies the 7z executable. Do not compare new run logs against the old checksum list. The original captured package bytes, hashes and source code remain available in the evidence directory.

## Independent payload comparison

On Windows with Python 3.12 AMD64, clang and lld-link 21.1.6, llvm-dlltool and 7-Zip, this optional check recompiles each executable with the captured seed and compares its bytes to both the exported image and the extracted MSI cabinet member:

    python -B rebuild.py

The two recorded packages were checked against all six freshly compiled files. A different toolchain can emit different machine code. Rebuilding the MSI container itself also creates fresh identifiers.
