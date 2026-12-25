# X20 independent QEMU observations

## What the tests cover

The tests use two separately linked i686 console executables built by QA with LLVM and three random 32-bit data markers. Each executable has an entry point and real imports. The input files are kept as .bin for offline inspection. The guest sees the same candidate.exe name in all eight runs. No QA-specific commands, kernel patches or entry-point execution are needed.

The candidate ISO under pin.json was installed in QEMU from scratch on a blank 2 GiB disk. The guest installer and every boot reported the pinned build ID. Before each trial the harness verified the clone against the installed disk, copied a single input into Downloads on that stopped clone and checked its bytes. Each clone booted without ISO. The desktop automation uses ordinary pointer and keyboard events to choose Windows Apps, Check a Windows file and then candidate.exe. See selected.png and result.png, the raw serial log and observation.json for each trial. The latter includes the text read from the guest worker output buffer and before/after disk state.

- alpha and beta use different preferred bases, including relocation in opposite directions, and have different code, imports and zero-fill sizes. The first pointer at RVA 0x300c in both images must resolve to 0x41003000 and read the first random marker from the actual mapped bytes.
- For those two trials a loopback-only QEMU debugger sets a hardware execution breakpoint at the installed kernel symbol pe32_release20, just before the isolated address space is released. QMP supplies the stopped CPU state. Using the guest-reported address-space root, capture.py reads the four levels of page-table entries and all image and import adapter pages directly from guest physical RAM. It does not write guest memory. The saved page files are named by virtual address. The guest's own PE32_PAGE lines do not determine which physical bytes are read.
- oracle.py uses pefile 2024.8.26 to decode headers, sections, base relocations and imports independently. The expected memory image is reconstructed from file bytes, zero-fill, relocation delta, and the expected Engacer adapter ABI. verify.py compares the entire image, the bound adapter instructions for the imported APIs, page permissions, serial output and UI report. The intermediate target words in the relocation log are checked in sequence before import binding. Actual known pointers are checked again against the captured final image.
- alpha-plain and beta-plain replay the same bytes without the debugger. Their serial map and completion reports must agree with the independent reference. The plain runs do not capture physical pages.
- truncated removes the last 17 bytes of the last section. overlap gives the data section the same virtual address as the previous section. Both should be rejected at header validation. badimport moves a DLL name outside the image and badreloc changes the type of a fixup. These must fail before readiness. None of the four negative trials uses a debugger.

No application is installed by file inspection. Neither x86 execution, service behavior nor compatibility with third-party installers is established here. Seeing distinct paging roots is evidence of a separate mapping, not a complete isolation audit. Monitoring covers retained boot and serial logs for storage error 1117, hexadecimal 0x45d and quarantine messages. Offline observation mutations exercise the verifier and do not count as additional VM runs.

## Offline verification

Use Python 3.12 and ordinary dependencies. With this folder as the current directory:

    python -m pip install pefile==2024.8.26
    python -B verify.py

SHA256SUMS covers the individual QA files. For authenticity compare the outer evidence ZIP with the release checksum and check the pinned ISO separately.

## New live trial

Use a Windows host with the project's QEMU/OVMF toolchain, LLVM and Python environment. Run from the exact runtime source commit recorded in pin.json with the matching build output in dist, including symbols for the installed kernel. media.py deliberately rejects different build artifacts or checkout contents. Do not run these commands inside the retained evidence directory.

Copy the Python scripts, probe.c, pin.json, fixtures.json, inputs directory and both reference JSONs to a fresh folder outside the source tree. Set QA to that folder or substitute its absolute path below. The base and eight named trial output folders must not exist yet. In PowerShell from the source checkout:

    python -B "$QA/media.py"
    python -B "$QA/run.py"
    python -B "$QA/oracle.py"

To generate fresh marker values instead, run fixtures.py before run.py. Live measurements vary, so their hashes are not expected to match retained logs or screenshots. To evaluate new observations independently of retained checksums:

    python -B -c "import sys; sys.path.insert(0,sys.argv[1]); import verify as v; v.check_base(); [v.check(k,*v.capture(k)) for k in v.trials]" "$QA"
