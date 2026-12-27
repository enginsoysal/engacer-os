# X36.6 experiment with standalone diagnostic reader v7

Firefox remains uninstalled. This is a separate x64 program interpreting PE32 instructions from an MSI inside an unchanged Engacer guest. An API lookup can advance even if the corresponding function has not yet been called. These isolated results do not demonstrate native browser execution or integration with Windows Apps.

## Procedure

The new clean installation used QEMU TCG, 512 MiB RAM and an empty sparse 2 GiB disk. The candidate X36.5 ISO SHA-256 was 1f9bb269692de54b7127227e147e0e7aedf5c9e04d63218922f18a30f182b3e8. The build source was 6048c26bece594e7d8686350b4f6c0975f64a560 and the QA checkout HEAD was 6048c26bece594e7d8686350b4f6c0975f64a560. All 13 artifacts and 982 manifest-listed source files were checked. Each new trial boots from an independent digest-checked clone without the ISO. Each receives only the single-program test MSI in Downloads and its own Documents/input.msi. Only the reader is installed through Windows Apps.

The x64 reader was rebuilt independently. Its SHA-256 matched both the supplied executable and the guest-installed copy. Before provisioning, the test MSI cabinet contents were compared to the reader. Each PE32 fixture was extracted from its MSI Binary stream with type 3074 action and compared to its independent build. All PE tests use LLVM and no C runtime. No executable files, vendor files or MSI packages are distributed with these observations.

## Cases and limitations

* valid uses the signed, unmodified Firefox win64 en-US MSI. Authenticode, SHA-256 and SHA-512 were checked again. inspect_input.py uses Windows Installer metadata, 7-Zip and pefile to establish the helper dimensions and direct imports. KERNEL32.DLL!GetProcAddress requests LoadLibraryW after 2,238,756 interpreted steps. The underlying provider lookup succeeds. This reader cannot bridge that lookup. It stops with reason 1 and status 50. It reports no conversion calls by this vendor helper.
* scalar-static and scalar-dynamic exercise the same PE32 C test with direct imports and LoadLibraryA/GetProcAddress respectively. Both require the initial ANSI file mode, a change to OEM file mode after SetFileApisToOEM and persistence of that new mode across subsequent calls. They check ACP and OEMCP both equal 65001. They require two distinct last-error values to survive SetLastError/GetLastError. The first is derived from the tick count, PID and random seed.
* The process and thread identifiers must be nonzero and stable. The intended exit equals a fresh seed plus the process ID. verify.py cross-checks this using the independent guest kernel W8_TASK record and process exit line. The tick count must advance within 512 repeat samples and within 30 seconds of guest time. The experiment has no second independent source for the thread ID or exact tick count.
* WideCharToMultiByte requires UTF-8 sizing of 12 bytes, rejection of an 11-byte capacity with last error 122, exact bytes 41 c3 a9 e2 82 ac f0 9f 9a 80 21 00 and intact guards. With CP1252 and WC_NO_BEST_FIT_CHARS the PE requires euro, e acute, U+4E2D and NUL to yield 80 e9 21 00 with the specified fallback !, a true substitution flag and intact guards.
* The malformed UTF-16 pair D800 0041 with explicit length two and flags zero must yield size four and bytes ef bf bd 41. Flags 0x80 must instead return zero and last error 1113 during sizing. reference.py establishes these expected results by calling the host Windows API. This tests the standalone reader calling the guest conversion provider. The full stock Windows Apps installation path is outside this test.
* The PE checks bytes and return values itself. Only the complete path returns seed plus PID. Failed checks use values between 201 and 231. The reports carry exit codes and counters rather than a copy of the converted bytes.

## Module lifetime

The independent module PE loads KERNEL32.DLL twice using different casing and requires the same logical handle. It resolves GetCurrentProcessId, invokes it, releases one reference and resolves and invokes the query again. It requires the same PID. After releasing the other reference it checks both an additional FreeLibrary and a GetProcAddress on the expired logical handle. Both must fail and set error 6. Only the complete sequence returns the seed plus the PID. The verifier compares that result to the guest serial log and checks the reader's recorded load and release counters. This only tests the diagnostic reader's logical reference lifetime. It is not a general native DLL unload test.

## Compilation profile

The two conversion cases use byte-identical scalar PE inputs from v6. All three fixture programs use -mno-sse -mno-sse2. LLVM builds containing XMM instructions failed in earlier reader trials. This round does not retest or resolve that limitation. wide.json supplies the original seed values. Ordinary compiler inputs listed in that metadata were not executed here.

## Interpreting evidence

The 588-byte report export must agree with the live post-job snapshot and final disk bytes. The first eight little-endian DWORDs are version, interpreter stop, steps, reads including instruction fetches, writes, helper length, mapped image size and entry RVA. Four 128-byte character fields follow for DLL, symbol, module and request, each NUL-terminated and zero-padded. The final eleven DWORDs are loads, lookup result, releases, counts of Initialize, Enter, TryEnter, Leave and Delete, guest ExitProcess code, conversions and last-error queries. The shell reports nonzero statuses as failed jobs. A report alone cannot independently prove interpreter execution order or instruction counts.

## Replay

Run python -B verify.py for offline consistency checks, including changed DWORDs compared with disk observations, semantic changes, altered statuses and storage error 1117. Check SHA256SUMS separately. Run scalar_fixture.py and module_fixture.py with the rebuild argument for byte-identical PE recompilation using Windows x64 CPython 3.12, pefile and LLVM. With the worker sources and pinned emulator checkout available, run rebuild.py from the Engacer checkout with those directories as arguments.

For fresh replay use a separate scripts directory, the original source checkout, its pinned dist build, stock QEMU, Windows Installer and 7-Zip. Run media.py and base.py. Check the original installer using vendor.ps1 and inspect_input.py. Pass the built development reader to fixtures.py, then run scalar_fixture.py and module_fixture.py without arguments. From the Engacer checkout, run trial.py for valid, module, scalar-static and scalar-dynamic, passing each label and its MSI data path. Re-run verify.py against the fresh set. New product identities, MSI digests and random exit values vary. Keep each experiment separate.



The installation and four trial logs showed no error 1117. The module code was 41 (31 plus PID 10). Scalar exit codes were 107 and 122 (seeds 97 and 112 plus PID 10). These are deliberate application statuses.
