# X24 independent i386 thread and TLS trial

The exact runtime commit, ISO SHA-256 and kernel build are in pin.json. media.py checks the supplied artifacts and the committed source files against the build manifest. This is a functional test of specific operations with generated applications. It does not establish general Windows compatibility.

## Live procedure

A fresh installation uses the ISO, a 512 MiB QEMU machine and a 2 GiB sparse disk. After the VM exits, base.py checks the catalog for an empty Windows app inventory. The tester checks two independent disk clones against the resulting disk hash. On each stopped clone the tester places one generated MSI in Downloads. The guest installs the MSI via Files and cold boots again before launching the x64 parent from Windows Apps. Both guest starts use the installed disk with no attached ISO.

Each MSI is generated after the ISO with its own product ID and random seed. Both contain the same i386 worker. Each x64 parent supplies its seed on the command line. The child allocates one dynamic TLS index and stores the seed in the main thread. Two additional threads check that this index starts at zero in their own threads. They store different values derived from the seed and signal two manual-reset events. The main thread waits for both workers to become ready.

One ready event is checked again, then reset. The main thread waits 75 ms on that event while neither worker has permission to advance. The program measures elapsed guest time using GetTickCount. The observation checks WAIT_TIMEOUT, zero progress, two live workers, a timeout on each immediate join and the intact main TLS value. The guest clock is a functional check, not an external precision timer.

The main thread then signals the first of two auto-reset events. Workers repeatedly hand control to each other. Each turn checks that the gate has consumed its signal and that the TLS value matches the previous one. After 23 turns the first worker returns a DWORD. The other thread waits for main to confirm the first join. It then completes turn 24 and exits using ExitThread. The main thread joins the second worker, checks its own TLS, closes all handles and frees the TLS index. It checks that a write using the freed index fails. This build allocates the lowest free slot. The next allocation reuses the index and starts at zero. The test checks that observed reuse without assuming a general Windows allocation order.

## Independent observations

The parent records B before creation, C for returned process and thread IDs, E after waiting and reading the child exit status, and Z after completion. Its counter advances by 3070. A zero parent exit alone is insufficient. Guest program records are available in the worker field of each observation.json.

| Record | Values in hexadecimal |
|---|---|
| P | Child PID, main TID, FS-reported TID, TEB address, seed, TLS index and both created worker TIDs |
| W | Reset event wait result, two immediate thread wait results, two live exit statuses, main TLS, steps, elapsed guest milliseconds |
| T | Step, worker index, round, API TID, FS-reported TID, TEB address, TLS before update, computed next value and captured entry ESP |
| J | Worker index, TID, join wait result, exit code, completed steps, main TLS, FS-reported TID and TEB address |
| D | Completed steps, main API TID, FS-reported TID, TEB address, stale write result, reused index, initial value |

The verifier reads PE machine types and import names from the installed fixture images. It checks the separately captured hashes after installation and execution. For every worker turn, it compares thread identity with both CreateThread and FS, verifies distinct stable TEBs, and computes the expected value separately using Python integers. The initial values are seed XOR 0x3562a417 and seed XOR 0xb5c18d73. Each step multiplies the prior value by 1664525 and adds 1013904223, then XORs the result with the zero-based round plus 73 times the one-based worker number. Results wrap to 32 bits.

The worker entry records ESP before any C prologue, then jumps to its ordinary stdcall routine. The verifier checks the X24 layout of ESP 20 bytes below the TEB and verifies 16-byte alignment of ESP plus four. The verifier compares both independently calculated final values to the observed joins and kernel PE32_THREAD_EXIT records. The remaining thread count must drop to two, then one, including main. The child and parent must subsequently complete. The trial tests coordinated handoffs, not simultaneous execution on multiple CPU cores or exhaustive thread safety.

The verifier checks for storage error 1117, hexadecimal status 0x45d and quarantine markers in the five retained serial logs. Offline changes to observations test rejection logic and are not extra guest executions. These tests do not establish physical machine support, static TLS callbacks, named synchronization, or third-party application support.

## Offline verification

Use Python 3.12 from this directory:

    python -B verify.py

SHA256SUMS covers the supplied code, screenshots, inputs, logs and measurements. Check the outer evidence archive separately against the published release digest. Local checksums alone do not authenticate an archive.

For a separate payload check on Windows, use Python 3.12 AMD64, clang and lld-link 21.1.6, llvm-dlltool and 7-Zip. This recompiles each executable with the captured seed and compares its bytes to the exported image and the extracted MSI cabinet member:

    python -B rebuild.py

Different compilers can emit different machine code. Recreating the MSI itself also chooses fresh identifiers.

## New live run

Use the project's Windows x64 build and QEMU/OVMF environment. Copy the scripts, C files, inputs directory, fixtures.json and pin.json to a new directory outside the checkout. Point $QA to that directory. Run from the pinned runtime source commit with matching dist output including the installed kernel map:

    python -B "$QA/run.py"
    python -B -c "import sys; sys.path.insert(0,sys.argv[1]); import verify; verify.main()" "$QA"

To choose fresh random values, omit the copied inputs and fixtures.json and run fixtures.py in that copy before run.py with Python 3.12 x64, LLVM and 7-Zip available. The optional first argument to fixtures.py specifies the 7z executable. Do not compare fresh run logs against the retained checksums.



