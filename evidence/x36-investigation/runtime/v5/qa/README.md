# X36.3 experiment with standalone diagnostic reader v5

Firefox remains uninstalled. This is a separate x64 program interpreting PE32 instructions from an MSI inside an unchanged Engacer guest. An API lookup can advance even if the corresponding function has not yet been called. These isolated results do not demonstrate native browser execution or integration with Windows Apps.

## Procedure

A fresh installation used QEMU TCG, 512 MiB RAM and an empty sparse 2 GiB disk. The stock X36.1 ISO SHA-256 was 094d2827d9e2c3f53cf40e832f94bcda8201a1a128ca66b000d889f9e82e5928. The build source was e54a5e430a047311fd659231b88c86632b0bee1c and the QA checkout HEAD was 3dc039367a70109a3465591f798cd7ca65666fdc. All 13 artifacts and 982 manifest-listed source files were checked. Each trial boots from an independent digest-checked clone without the ISO. Each receives only the single-program test MSI in Downloads and its own Documents/input.msi. Only the reader is installed through Windows Apps.

The x64 reader was rebuilt independently. Its SHA-256 matched both the supplied executable and the guest-installed copy. Before provisioning, the test MSI cabinet contents were compared to the reader. Each PE32 fixture was extracted from its MSI Binary stream with type 3074 action and compared to its independent build. All PE tests use LLVM and no C runtime. No executable files, vendor files or MSI packages are distributed with these observations.

## Cases and limitations

* valid uses the signed, unmodified Firefox win64 en-US MSI. Authenticode, SHA-256 and SHA-512 were checked again. inspect_input.py uses Windows Installer metadata, 7-Zip and pefile to establish the helper dimensions and direct imports. KERNEL32.DLL!GetProcAddress requests AreFileApisANSI after 2,238,726 interpreted steps. The native lookup succeeds, but the interpreter stops with reason 1 and status 50. It reports no conversion call from this vendor helper.
* utf reuses the previous reverse conversion test input. The PE requires a seven-unit size result for a NUL-terminated source, then zero with six available units and error 122 obtained via GetLastError. The final conversion must return seven. The fixture compares 0041 00e9 20ac d83d de80 0021 0000, including the supplementary character's surrogate pair, and checks both buffer guards. The successful path returns 30.
* lock reuses the earlier independent PE32 lock fixture. It checks recursion depth and owner across Initialize, Enter, TryEnter, two Leave calls and Delete. The intended exit code is 142. Only the normal lock input was rerun.
* scalar-static and scalar-dynamic exercise WideCharToMultiByte with direct imports and LoadLibraryA/GetProcAddress respectively. Both require UTF-8 sizing of 12 bytes, rejection of an 11-byte capacity with last error 122, exact bytes 41 c3 a9 e2 82 ac f0 9f 9a 80 21 00 and intact guards. With CP1252 and WC_NO_BEST_FIT_CHARS they require euro, e acute, U+4E2D and NUL to yield 80 e9 21 00 with the specified fallback !, a true substitution flag and intact guards. The PE compares bytes itself. Only the complete path returns the independently selected values 85 and 111. Failed checks use 201 through 216. The reports carry exit codes and counters rather than a copy of the converted bytes.

**Known difference from Windows.** The malformed input D800 0041 with explicit length two and flags zero is rejected by this profile with error 1113. Running reference.py against the host Windows API yields a four-byte replacement sequence ef bf bd 41 and no failure. Windows rejects this input with 1113 when flags are 0x80. The v5 fixtures characterize the current refusal. It is not Windows-compatible behavior.

## Exception retained from the initial compiler profile

The first pair of LLVM builds (static, dynamic) stops with interpreter reason 3 and reader status 50 before the first conversion. These runs are failed application probes. Their observations remain in this kit. Both PEs include XMM instructions. A second pair compiled from the same C file with the same seeds and imports, adding -mno-sse -mno-sse2, isolates the conversion behavior. This comparison suggests an instruction-profile limitation. It does not prove which specific opcode caused the exception. The scope of any successful conversion test is the scalar build only.

To repeat both variants, first generate the ordinary inputs with wide_fixture.py and then run scalar_fixture.py. For recompilation of the scalar PE files use scalar_fixture.py rebuild. Both use the same wide.c and independently verify the PE import names.

## Interpreting evidence

The 588-byte report export must agree with the live post-job snapshot and final disk bytes. The first eight little-endian DWORDs are version, interpreter stop, steps, reads including instruction fetches, writes, helper length, mapped image size and entry RVA. Four 128-byte character fields follow for DLL, symbol, module and request, each NUL-terminated and zero-padded. The final eleven DWORDs are loads, lookup result, releases, counts of Initialize, Enter, TryEnter, Leave and Delete, guest ExitProcess code, conversions and last-error queries. The shell reports nonzero statuses as failed jobs. A report alone cannot independently prove interpreter execution order or instruction counts.

## Replay

Run python -B verify.py for offline consistency checks, including changed DWORDs compared with disk observations, semantic changes, altered statuses and storage error 1117. Check SHA256SUMS separately. Run lock_fixture.py, utf_fixture.py and wide_fixture.py with the rebuild argument for byte-identical PE recompilation using Windows x64 CPython 3.12, pefile and LLVM. With the worker sources and pinned emulator checkout available, run rebuild.py from the Engacer checkout with those directories as arguments.

For fresh replay use a separate scripts directory, the original source checkout, its pinned dist build, stock QEMU, Windows Installer and 7-Zip. Run media.py and base.py. Check the original installer using vendor.ps1 and inspect_input.py. Pass the built development reader to fixtures.py, then run each fixture script without arguments. From the Engacer checkout, run trial.py for valid, lock, utf, static, dynamic, scalar-static and scalar-dynamic, passing each label and its MSI data path. Re-run verify.py against the fresh set. New product identities, MSI digests and random exit values vary. Keep each experiment separate.
The fresh installation and seven runs showed no error 1117 in the captured logs. profile.py rebuilds both wide variants to check the instruction profiles.
