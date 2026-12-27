# Cross-architecture KERNEL32 guest observations

The same probe.c is linked for i386 and x86-64 against the same 19 imports. Eleven are the APIs under test. Other imports provide process, error and I/O services. Each executable ships in a generated MSI of the matching architecture. The two applications have distinct product IDs. Each test installs via Files and Windows Apps on a separate clean clone, verifies the extracted file, and runs it from Installed apps. The same 59,200-byte input file is supplied to both. The reports contain raw return values, error codes, canaries and buffer bytes. No guest-side assertions decide whether those API results meet expectations.

## Checks per architecture

- GetFileSize on a real ordinary file before and after a read, with and without the high-word output, then on a closed handle and minus one. The next four file bytes confirm the calls did not alter the offset. The observed file is below 4 GiB. This does not test a nonzero high word.
- MulDiv on 46 directed and 210 random signed triples, including negative ties, zero denominator, near-limit quotients, INT_MIN inputs and product overflow. The stored reference comes from Windows KERNEL32 on the development host. Python separately recomputes all values with integer quotient and remainder, using the observed INT_MIN operand exception. No reference result is provided to either guest.
- GetSystemDirectory, GetWindowsDirectory and GetSystemWindowsDirectory, each in ANSI and UTF-16 forms. Each is called with null and zero capacity, a buffer one unit short, an exact fit, excess capacity, and null with nonzero sufficient capacity. Each observation contains 64 bytes including guards. The verifier checks capacity, return count, termination, every untouched byte and the error slot.
- lstrlenA and lstrlenW count bytes or UTF-16 units. Inputs include UTF-8 bytes and the corresponding surrogate pair, a suffix, empty and null strings, bytes after embedded NUL, and long strings spanning pages. The wide stress input also includes unpaired surrogates.
- GetVersion must report Engacer's chosen 6.1 build 7601 compatibility profile. This is a declared profile, not a detection of the host. Directory aliases and exact error side effects likewise test the Engacer contract. The Windows host comparison is specific to MulDiv.

The verifier checks PID and product identity separately before comparing the two reports byte for byte after the PID and pointer width fields. Nine altered reports per architecture exercise negative checks independently of SHA-256. Checks for 1117 cover recorded serial logs, notices and worker output.

## Environment and reproduction

No ISO is generated or mounted. pin.json names the older donor disk only. The native.json record identifies artifacts from the installed development kernel build. Two stopped sparse clones receive the corresponding EFI partition and CRC-paired build ID in existing installation records, runtime8.elf, msi.dll and msiexec.exe, matching MSI and common challenge. Each QEMU boot uses 512 MiB. No claim is made for OS installation or upgrade, simultaneous isolation, arbitrary file sizes, complete Windows compatibility or unrelated APIs.

Use python -B verify.py for recorded evidence. To check the two PE hashes on Windows use Python 3.12 AMD64 and LLVM and invoke rebuild.py shared32 and rebuild.py shared64 from the evidence kit. Binaries and disks are excluded. In a separate kit copy, running fixtures.py CASE builds a fresh MSI for each case with new product and package identifiers. The common challenge is frozen unless input.py is run again on Windows to regenerate it and capture new Windows reference values. Use the original commit, project build dependencies and QEMU. From repo root set PYTHONPATH to tools/build with project dependencies available, run devkernel.py and then control.py KIT/CASE/inputs BASE CASE with each case and kit location substituted. BASE contains the clean donor base.json and a disk text file pointing to its local image. Output goes to ../dev36/CASE, which must be fresh. For fresh checks retain the new build and fixture metadata alongside the observations.

## Observed result

Both processes exited 0 on build 455d84030ee479c6b87b2c70c6f54ef3. For each architecture 304 observations agreed with the independent checks. All 3,424 result bytes after identity and width matched across architectures. Each negative control was detected, for 18 total. No 1117 signature appeared in either recorded boot or Windows job.
