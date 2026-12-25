# X23 independent i386 arithmetic exception trial

The exact runtime commit, ISO SHA-256 and kernel build are in pin.json. media.py checks the supplied artifacts and the committed source files against the build manifest. These generated MSI fixtures exercise a specific native exception path. They do not establish general Windows compatibility.

## Live procedure

A fresh installation uses the ISO, a 512 MiB QEMU machine and a 2 GiB sparse disk. After the VM exits, base.py checks the catalog for an empty Windows app inventory. The tester checks two independent disk clones against the resulting disk hash. On each stopped clone the tester places one generated MSI in Downloads. The guest installs the MSI via Files and cold boots again before launching the x64 parent from Windows Apps. Both guest starts use the installed disk with no attached ISO.

Each MSI is generated after the ISO with its own product ID and random even seed. Both contain the same i386 worker binary. Each parent supplies three successive values on the command line. The first and third children set a top-level exception filter. The middle child does not. All three execute the same integer DIV with zero in ECX.

The parent records B before creation, C for returned process and thread IDs, E after waiting and reading the child exit status, and Z after all three runs. Its counter advances by 3070 for each completed child. The parent's zero exit alone does not count as success.

## Independent observations

The Python reader extracts the unique DIV ECX and subsequent ADC EAX instruction from executable PE sections, uses the X20 i386 mapping base 0x41000000 and checks both absolute addresses against the worker and kernel. The fixture uses 32-bit Windows exception record and CONTEXT offsets directly, without including kernel headers. The worker's records contain:

- P contains the child process ID, command input, fault address, next address and handler address or zero.
- H contains the filter count, exception code, flags, address, argument count, context flags and 16 original context values starting with GS.
- R contains the command input, original ESP, FS and EFLAGS, then resumed EAX, EBX, ECX, EDX, ESI, EDI, EBP, ESP and FS.

For each handled divide, the verifier checks the original integer registers, stack, instruction pointer, selector values including FS 0x43, arithmetic flags, code 0xc0000094 and faulting address. The filter replaces saved EAX with 263 times the input plus 931 and sets the saved instruction pointer to the next instruction. The ADC adds 0x56781234 and the carry bit set before DIV. The verifier computes the result modulo 2^32 separately, checks the resumed registers and compares the result to both the parent and kernel exit observations. Kernel PE32_FILTER and PE32_RESUME events must occur in the expected order, associated with the right child ID, addresses and restored stack.

For vector zero the generic fault log's address field is a CR2 snapshot and does not specify the faulting divide. The verifier uses the instruction pointer and exception record for that comparison. The middle child must produce a divide exception and exit 0xc0000094 without a filter or resume. The next child must complete its independent computation. This demonstrates that the parent continues after this particular fault. It does not test concurrent unrelated processes or other exception mechanisms.

The verifier checks for storage error 1117, hexadecimal status 0x45d and quarantine markers in the five retained serial logs. Offline changes to observations test rejection logic and are not extra guest executions. These tests do not establish physical machine support, arbitrary fault recovery, structured exception handling chains or third-party application support.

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

