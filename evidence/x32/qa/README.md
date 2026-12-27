# X32 independent QEMU test of two concurrent private app environments

## Inputs

Two purpose-built x64 Windows MSI packages each contain a 32-bit and 64-bit console program, a private sample.dll for both architectures and a second private DLL in each architecture. The unique DLL names are meter.dll in Meter and remote.dll in Remote. Eight independently randomized DLL constants are compiled into the modules after the ISO was built. Four independent input words are not embedded in any executable. Only the two MSIs in Downloads and four seed documents in Documents are seeded on a stopped copy of a clean guest installation.

## Sequence

1. Install the pinned ISO on an empty sparse disk in QEMU. Compare the clean disk hash with a separate clone. The four subsequent starts all use the installed disk without the ISO. On the first, install both packages via Files and Windows Apps.
2. On the second boot, start Meter x86. Its reader asks GetTempPathW for the required size with a one-character buffer protected by a guard, then reads the actual path. It reads a seed and opens C:\Windows\System32\sample.dll. It copies the opened bytes to a document, loads the DLL and calls its exported function. The export multiplies by 2654435761, adds the process attach count and XORs the result with a private constant using unsigned 32-bit arithmetic.
3. Each reader writes a derived word to common.dat in its own temporary directory and the input to HKCU\Software\Field, value Data. Each also creates a second temporary file and registry value unique to that product. Each publishes a signal document containing its PID and the XOR of its input, PID and first DLL result. The host samples the first process's writes before starting Remote x64 using the Installed apps UI. The host does not supply either signal.
4. Both processes must read the peer signal before completing. Each reads back its files and registry values, calls its still-loaded sample.dll again using data from the peer, loads its own unique DLL and tries to open the DLL, temporary file and registry value found only in the other product. The common result depends on the shared-name registry value, temporary file and peer signal. The unique DLL result depends on the private registry value, private temporary file and peer PID. Each process writes a separate binary report for offline verification.
5. The third boot runs Meter x64 alongside Remote x86, using new challenges and document names. The fourth checks persistence of both products, saved records, private values and the absence of foreign temporary files.

The verifier checks both process creation events before either exit, the owner GUIDs, mutually consistent peer signals, expected DLL bytes and results, registry records, temporary file contents, status codes, output persistence and serial logs. The parallel job is logged as a second Windows task and uses the kernel's secondary process slot. A zero guest exit alone does not establish a correct result. This test covers the specified isolation cases with purpose-built programs. It does not establish arbitrary third-party installer compatibility.

## Reproduction

Run python -B verify.py for offline review and 40 negative controls. These change copies of evidence in memory. Individual output mutations are paired with matching altered hashes in the initial disk sample so the verifier must check actual contents. On Windows with Python 3.12 AMD64, the matching LLVM toolchain and 7-Zip, run python -B rebuild.py to reconstruct all twelve binaries and compare them to the two independently extracted MSI payloads.

For a new live run copy the Python files and probe.c to an empty directory. From a checkout at the pinned commit with its M14LOCAL candidate under dist and QEMU dependencies available run python -B PATH-TO/start.py. Run verify.py, rebuild.py and media.py after completion from the checkout. Random inputs, product identities and hashes will differ. Preserve the fresh pin, fixture metadata, installers, observations and serial logs together. Disk images and private host paths are excluded from publication.
