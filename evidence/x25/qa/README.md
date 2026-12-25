# X25 independent private DLL trial

The exact runtime commit, ISO SHA-256 and kernel build are in pin.json. media.py checks the supplied artifacts and the committed source files against the build manifest. This is a functional test of specific operations with generated applications. It does not establish general Windows compatibility.

## Live procedure

A fresh installation uses the ISO, a 512 MiB QEMU machine and a 2 GiB sparse disk. After the VM exits, base.py checks the catalog for an empty Windows app inventory. The tester checks two independent disk clones against the resulting disk hash. On each stopped clone the tester places one generated MSI in Downloads. The guest installs the MSI via Files and cold boots again before launching the x64 parent from Windows Apps. Both guest starts use the installed disk with no attached ISO.

Both MSI packages are generated after the ISO. Each has a fresh product identifier and a different random seed compiled into parent.exe. Each parent supplies its seed on the command line to the same i386 worker. The MSI installs two i386 libraries and separate x64 and refused-attach control libraries beside the EXE. The worker loads orbit.dll by basename using LoadLibraryW. That library statically imports Mix from wheel.dll. Both DLLs have HIGHLOW fixups, the same preferred base and distinct private state.

Each trial uses two full cycles. In each cycle the worker obtains Fold by name and calls it, then loads orbit.dll again and loads wheel.dll explicitly. It obtains Mix by name and calls it directly. The second Fold is called after releasing the explicit dependency reference and one of the orbit references. The worker then releases the final reference and records the observed detach order. No code at an unloaded address is called. A separate attempt to load wide.dll between cycles tests rejection of the wrong architecture. The x86 control reject.dll writes directly to the console from DllMain on attach and detach. It deliberately refuses initialization. The verifier checks the callback sequence, matching module bases, the failed load result and the unmap before a fresh successful cycle.

## Independent observations

The parent records B before creation, C for returned process and thread IDs, E after waiting and reading the child exit status, and Z after completion. Its counter advances by 3070. A zero parent exit alone is insufficient. Guest program records are available in the worker field of each observation.json.

| Record | Values in hexadecimal |
|---|---|
| P | Child PID, input |
| L | Cycle, argument, original and repeated orbit handles, wheel handle, Fold and Mix addresses, both first results |
| A | Shared observation array after calling both exports |
| N | Missing export lookup result and error 127 |
| V | Fold address and result after partial release |
| K | Observation array before final release |
| U | Observation array after final release |
| G | Stale Fold and Mix lookups, both null with error 126 |
| W | x64 library lookup, null with error 193 |
| R | Refused DLL's DllMain reason (1 then 0) and its module base |
| Y | Refused library lookup, null with error 1114 |

The nine observation words are the detach sequence counter, wheel and orbit attach counts, Mix and Fold call counts, orbit and wheel detach positions, and both module bases recorded by DllMain. Each export retains the address of the live observation array until detach. DllMain writes the detach positions directly. The verifier expects one attach per DLL and no early detach, then orbit detaching first and wheel second. It checks that a second cycle starts with fresh DLL state.

The independent Python reader checks PE machine types, the DLL bit, named imports, relocations and export addresses. It compares both module paths with the installed private folder and the logged mapping bases with the worker handles. Expected function addresses are computed from the mapped base and export RVA. The verifier also requires matching unmap events and computes export results separately with Python integers. Mix multiplies its input by 2654435761, adds its one-based call number and XORs 0x173bedc5. Fold calls Mix on its argument XOR 0x536927c1 and adds 113 times its own one-based call number. Arithmetic wraps to 32 bits. The three calls use successive inputs. The second cycle starts 3571 higher. The worker exit combines the two per-cycle XOR results, weighting the first by 17. The verifier checks the result against the parent and kernel.

Monitoring covers storage error 1117, hexadecimal status 0x45d and quarantine markers in the five retained serial logs. Offline changes to observations test rejection logic and are not extra guest executions. These tests do not establish physical machine support, arbitrary DLL search orders, concurrent loading, cross-product isolation on the same live disk, or third-party application support.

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





