# X36.2 diagnostic experiment, reader format 4

**Firefox remains uninstalled.** A separate experimental x64 reader in the stock X36.1 guest interprets x86 instructions as data. The original Mozilla installer is an input file. No browser, general x86 installer bridge or production integration is established by this test.

## Setup

The ISO came from build commit e54a5e430a047311fd659231b88c86632b0bee1c. QA checkout HEAD was 6ef41b0eff6980ba8ea41b43057c280756677bf8. All 13 artifacts and 982 manifest-listed sources were checked. The base was the retained clean QEMU TCG install from the preceding trial on this same ISO, with 512 MiB RAM and an empty 2 GiB sparse disk. Every experiment boots an independent clone checked against that base digest, with the ISO disconnected. Each receives only the single-program test MSI in Downloads and its own Documents/input.msi. Only the reader is installed through Windows Apps.

The x64 reader was rebuilt independently. Its SHA-256 matched both the supplied executable and the guest-installed copy. The test MSI cabinet contents were compared to that file before provisioning. No executable files, vendor files or MSI packages are distributed with these observations.

## Cases

* valid uses the signed, unmodified Firefox win64 en-US MSI from the earlier test. Authenticode, SHA-256 and SHA-512 were checked again. inspect_input.py uses Windows Installer metadata, 7-Zip and pefile to establish the helper dimensions and direct imports. The reader stops at KERNEL32.DLL!GetProcAddress requesting WideCharToMultiByte. A successful native lookup is recorded but the function is not called. The guest process returns 50. All lock, conversion and last-error counters are zero on this input. The original Mozilla helper does not exercise the conversion implementation in this trial.
* lock uses an independently compiled PE32 with only LoadLibraryA, GetProcAddress and ExitProcess in its import table. It dynamically resolves five critical-section functions and checks the observable x86 state. It requires zero initial depth and owner, a nonzero owner and depth 1 after Enter, the same owner and depth 2 after TryEnter, then depth 1 and finally no owner and depth 0 after two leaves. It deletes the section and exits with a randomly selected code (142 in this run). Distinct exit codes identify failed checks in lock.c. The observed status 142 is intentional. The shell reports it as a failed job because it is nonzero.
* utf exercises UTF-8 conversion with a static, independently compiled fixture. The input is A, U+00E9, U+20AC, U+1F680, ! and a NUL. The PE requires a seven-unit size result for a NUL-terminated source, then a zero return with six available units and error 122 obtained via GetLastError. The final conversion must return seven. The fixture compares the output against 0041 00e9 20ac d83d de80 0021 0000, including the supplementary character's surrogate pair, and checks both buffer guards. Only that path reaches the independently random exit code 30. Broken checks return different values in the 201–211 range. The report counters must also show three conversion calls and one last-error query. The code in utf.c checks the buffer directly. The raw report contains the resulting exit status and counters, not a second copy of the converted buffer.

Both test programs are compiled from the supplied source files and use only LoadLibraryA, GetProcAddress and ExitProcess as static imports. Their bytes are placed into separate MSI Binary streams with a type 3074 action and independently extracted for byte comparison. The input programs are not Firefox components. The same lock MSI as in the preceding trial was reused. The unowned branch in lock_fixture.py is historical and was not rerun here.

## Interpreting evidence

The stopped 588-byte report export must agree with the live post-job snapshot and final disk bytes. The first eight little-endian DWORDs are version, interpreter stop, steps, reads including instruction fetches, writes, helper length, mapped image size and entry RVA. Four 128-byte character fields follow for DLL, symbol, module and request. The final eleven DWORDs are loads, lookup result, releases, counts of Initialize, Enter, TryEnter, Leave and Delete, guest ExitProcess code, conversions and last-error queries.

No error 1117 was detected in the four logs. Format 4 requires all bytes after each first NUL to be zero. The verifier checks this for all four fields in all three runs. No residual bytes were seen. The static import check cannot independently establish the interpreter's execution order or instruction counts.

## Replay

Run python -B verify.py for offline consistency checks, including individual changed DWORDs compared with disk observations, altered statuses and storage error 1117. Check SHA256SUMS separately. Run python -B lock_fixture.py rebuild and python -B utf_fixture.py rebuild for byte-identical PE recompilation using Windows x64 CPython 3.12, pefile and LLVM. With the worker sources and pinned emulator checkout available, run rebuild.py from the Engacer checkout with those directories as arguments.

For fresh replay use a separate scripts directory, the original source checkout, its pinned dist build, stock QEMU, Windows Installer and 7-Zip. Run media.py and base.py. Check the original installer using vendor.ps1 and inspect_input.py. Pass the built development reader to fixtures.py, then run lock_fixture.py and utf_fixture.py without arguments. From the Engacer checkout, run trial.py for valid, lock and utf, passing each label and its MSI data path. Re-run verify.py against the fresh set. New product identities, MSI digests and the random lock exit code vary. The evidence from separate runs must not be mixed.

