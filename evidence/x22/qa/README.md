# X22 independent QEMU functional test

The runtime commit, exact ISO SHA-256 and kernel build are recorded in pin.json. media.py checks the candidate files and committed inputs against the build manifest. These generated MSI fixtures are test applications. The results apply to the exercised imports and cases only.

## Procedure

A fresh installation uses the ISO, a 512 MiB QEMU machine and a 2 GiB sparse disk. After the VM exits, base.py checks the catalog for an empty Windows app inventory. The tester checks two independent disk clones against the resulting disk hash. Only while the clones are stopped, the tester places an MSI in Downloads and random input.bin and guard.bin files in Documents. The data is generated after the ISO is built. The existing OS disk API performs this fixture preparation. No expected output file is installed.

For each trial the guest installs the MSI via Files, then cold boots again before launching the x64 parent from Windows Apps. Both guest starts use the installed disk with no attached ISO. The two MSIs use distinct product IDs and different parent executables for the two input lengths. Both contain the same i386 worker. Neither executable contains the external random blocks. The parent starts the worker via CreateProcessW and collects its exit code. The child receives only its name and the byte count as its command line.

The worker uses native Win32 imports. Its I records contain the process ID, numbered operation, ESP before and after the call, return value, GetLastError, and a count or diagnostic value. The recorded ESP brackets each call including argument setup and stdcall cleanup. B, C, E and Z are the parent process records for startup, returned identity, child completion and parent completion. Parent exit alone is insufficient to pass.

| Operation | Measured action |
|---|---|
| 1 | Allocate 8192 writable bytes. Fill them with a deterministic pattern. |
| 2 to 5 | Open existing guard.bin, try writing 17 bytes from NULL and 8193 bytes from the two-page allocation, then close. Both writes must return false, error 998 and zero transferred bytes. |
| 6 to 9 | Open input.bin, try reading 17 bytes into NULL and 8193 bytes into the two-page allocation. Require the same errors, check each original byte, then release the memory. Record the retained pattern hash. |
| 10 to 12 | Allocate space for input and transformed output. Verify the fresh pages initially read as zero. Read all 8193 or 12317 bytes via the same handle, then close it. |
| 13 to 15 | Create output.bin, write the transformed data and close. |
| 16 to 18 | Open output.bin, read back the bytes and close. |
| 19 and 20 | Compare readback in the worker, release the allocation and confirm a repeat release fails with error 487. Record the readback hash and return it through ExitProcess. |

For byte i the worker takes input byte length minus one minus i and XORs it with the low byte of 139 times i plus 37. The Python verifier computes the result separately from the external block. It compares all bytes of input.bin, guard.bin and output.bin exported from the stopped guest, checks the recorded SHA-256 digests, and checks the worker's FNV-1a against the exit seen by both parent and kernel. The evidence includes the disk catalog before installation, after installation and after execution. The worker's original 8192-byte pattern and final checksum use 32-bit FNV-1a. Byte comparison is the independent file oracle.

The verifier checks for storage error 1117, hexadecimal status 0x45d and quarantine markers in the five retained serial logs. Offline changes to observations test rejection logic and are not extra guest executions. These tests do not establish hardware support, every Win32 memory flag or general third-party software compatibility.

## Offline verification

Use Python 3.12 from this directory:

    python -B verify.py

SHA256SUMS covers the supplied code, screenshots, inputs, logs and measurements. Check the outer evidence archive separately against the published release digest. Local checksums alone do not authenticate an archive.

For a separate payload check on Windows, use Python 3.12 AMD64, clang and lld-link 21.1.6, llvm-dlltool and 7-Zip. This recompiles each executable with the captured length and compares its bytes to the exported image and the extracted MSI cabinet member:

    python -B rebuild.py

Different compilers can emit different machine code. Recreating the MSI itself also chooses fresh identifiers.

## New live run

Use the project's Windows x64 build and QEMU/OVMF environment. Copy the scripts, C files, inputs directory, fixtures.json and pin.json to a new directory outside the checkout. Point $QA to that directory. Run from the pinned runtime source commit with matching dist output including the installed kernel map:

    python -B "$QA/run.py"
    python -B -c "import sys; sys.path.insert(0,sys.argv[1]); import verify; verify.main()" "$QA"

To choose fresh random values, omit the copied inputs and fixtures.json and run fixtures.py in that copy before run.py with Python 3.12 x64, LLVM and 7-Zip available. The optional first argument to fixtures.py specifies the 7z executable. Do not compare fresh run logs against the retained checksums.
