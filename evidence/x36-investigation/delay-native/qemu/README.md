# Native i386 delay-load trial

This development test exercises a normal LLD delay import directory and the native Windows API calls available to an application on the installed Engacer kernel. The fixture supplies its own small __delayLoadHelper2. Loading MSVCRT.dll and resolving registered exports are operating system functions. Delay-slot caching belongs to the application helper. The test does not establish support for arbitrary CRT exports, Microsoft's delayimp library, third-party installers or an ISO.

## Method

The two fixed-address x86 executables are compiled from probe.c with Clang and lld-link /delayload:msvcrt.dll. Neither image is post-processed. The only static imports are from KERNEL32.dll. The test uses the linker-created descriptor, import name table, initial import addresses and resolver thunks. The rebuild.py script independently parses these from linked images with matching hashes. The helper records its arguments, module state, resolution result and IAT values to a document. The verifier compares them to the parsed on-disk tables.

The positive program writes 512 challenge-derived bytes through eight malloc/free pairs. Logs must show the expected product, generation, PE32 process and exit. The first call of each function should invoke the helper once. The second delayed export must reuse the module handle. Further calls must skip the helper. The guest checks both live resolved slots, calls FreeLibrary once and exits. The verifier checks the resulting bytes separately.

The second guest imports checkAbsentExport36 through the same linker mechanism. Its helper records the real GetLastError after first clearing the error and observing a null GetProcAddress result. It leaves the original thunk in place, releases the module and exits with the captured code. The verifier requires 127. Seven in-memory mutations are tested against the result checks independently of file hashes.

## Boundaries and reproduction

Both boots use QEMU with 512 MiB and separate sparse clones of an existing guest. The pin.json ISO identifier is the donor history only. The native.json file records the independent hashes of the new installed kernel, EFI partition and three runtime files. The clone preparation updates the installation record's build ID and CRC and adds the fixtures while the disk is stopped. Windows Apps is opened by double-clicking each MSI inside Files. The harness confirms installation, checks extracted bytes and selects the installed executable. The two apps run on different clones. The identity check does not exercise simultaneous isolation. Checks for 1117 cover recorded serial logs, notices and worker output.

Run python -B verify.py for recorded evidence. Use the actual lowercase filenames. From the kit run python -B rebuild.py delayok and python -B rebuild.py delaymissing on Windows with Python 3.12 AMD64 and LLVM. The original guests and MSI binaries are excluded. Running fixtures.py CASE in a separate copy generates a fresh MSI, metadata and challenge for each case. This changes identifiers and hashes. Use the original commit, project build dependencies and QEMU. From repo root set PYTHONPATH to tools/build with project dependencies available, run devkernel.py and then control.py KIT/CASE/inputs BASE CASE with each case and kit location substituted. BASE contains the clean donor base.json and a disk text file pointing to its local image. Output goes to ../dev36/CASE, which must be fresh. For fresh checks regenerate layout.json with rebuild.py after removing only the local copy of that observation, and use new metadata and test observations.

## Results on 58ee8622b2b29318cfbe9305eb02abd5

The positive run used one module load and one successful release. Its two helper calls changed the malloc slot from 0x401406 to 0x40000310 and the free slot from 0x4013FC to 0x40000320. The guest exited 0 after eight allocation/free pairs. All 512 result bytes matched the independent calculation. The second application preserved the missing export slot, recorded a null target and exited 127. Both process identities matched the respective MSI product and installation generation 1. Seven modified observations were rejected. No storage error 1117 was observed in the two runs.

## Separate Firefox regression

A third clone uses the same developer ESP and runtime files. Run python -B verify_firefox.py to check recorded evidence. To reproduce, supply the unmodified Firefox 160.0.1 x64 MSI matching reference.json. From the repository root invoke checksource.py MSI and trial.py MSI SHA256 delayfirefox BASE. The verifier checks the native refusal, allowed buttons, staged bytes, cleanup, installation status and absence of an observed 1117. The helper is an i386 executable with writable and executable UPX0 and UPX1 sections. No attempt is made to override those permissions.

The Firefox worker exited 50. Only staging was available. The staged 95,785,328 bytes matched the original stream exactly. Cleanup removed the file, leaving a generation record and empty staging directory. No product was installed and the logs contained no 1117 signature.
