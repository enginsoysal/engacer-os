# X36.2 follow-up diagnostic workload on X36.1 media

**Scope.** This does not install or launch Firefox. An experimental x64 data reader is installed by itself in each test. It interprets the x86 helper as data using libx86emu and performs a module load and a name lookup, then stops without calling the resolved function. The browser MSI is never offered to the operating system's installer. A successful deployment of the reader is distinct from the reader's nonzero exit.

The ISO is the X36.1 build from e54a5e430a047311fd659231b88c86632b0bee1c. The QA checkout was at 6ef41b0eff6980ba8ea41b43057c280756677bf8. Those identifiers are recorded separately in pin.json. Before execution, all 13 artifacts and all 982 source files listed by the build manifest matched. The unchanged ISO was used to install on a new sparse 2 GiB disk in QEMU TCG with 512 MiB RAM. Each subsequent VM boots its own byte-matched clone from disk without the ISO.

## Inputs and comparison

* The valid and repeat clones received the same small test MSI carrying only reader.exe in Downloads plus the original Mozilla Firefox 160.0.1 win64 en-US MSI in Documents/input.msi. A new Windows Authenticode check returned Valid for Mozilla Corporation. Both digest algorithms were checked against the saved vendor records. The 95,924,224-byte input was rehashed on the guest disk before and after the reader run.
* inspect_input.py independently queries the CustomAction table through Windows Installer and extracts Binary.WrappedExe with 7-Zip. RunInstallNoDir in CustomAction has type 3074. The 95,785,328-byte stream matches the previous SHA-256. pefile reads its PE32 dimensions and imports without executing it. 
* The invalid clone used the same reader and no vendor data. The file at exactly the same path contained 4,096 zero bytes.
* A fresh build in a separate directory reproduced the reader's 137,216 bytes by SHA-256. The single cabinet payload was checked byte-for-byte before provisioning and the installed copy matched. Worker and library source identities are in worker.json. No executables or MSI packages are redistributed here.

## What was observed

For each guest, review and installation of the tool completed before its own job began. The valid case reported KERNEL32.DLL!GetProcAddress. Reported counts are interpreter counters, not measurements of hardware CPU instructions. The reader observed 2,238,636 steps, 4,621,442 reads (including instruction fetches) and 135,259 writes. The helper dimensions and reported import match the independently extracted PE data.

The second valid execution, on a fresh third clone, produced an identical 556-byte report. No error 1117 was detected across the four captured logs. The invalid input produced error 13 without any report. The reader always exits with code 50 after writing a report. That code by itself does not identify a reached import. verify.py requires a new 556-byte report, stop reason 1, nonzero counters, static input and import agreement, and equality of the raw bytes in both a paused guest snapshot and a stopped disk export. The first eight little-endian DWORDs are version, stop reason, steps, reads, writes, helper length, mapped image size and entry RVA. Four NUL-padded 128-byte fields contain DLL, import, provider module and requested export. Three trailing DWORDs report load count, symbol found and release count. The order and counters originate in this development interpreter. The static import table alone cannot prove call order. The recorded request was KERNEL32.DLL!LeaveCriticalSection. The tool reported one successful module load, a nonzero result from the native name lookup and one release. This is consistent with the provider table entry in user/windows8/api.c at line 2972. The lookup targets the x64 provider and no entry address is passed to the interpreted caller. This does not demonstrate execution of LeaveCriticalSection by the x86 helper.

## Recheck

Run python -B verify.py for offline consistency and negative checks. Verify SHA256SUMS separately. The report mutations test whether altered bytes are detected against separately captured disk observations. They are not mutations of guest code.

For a fresh run, copy the source scripts, pin.json and firefox-vendor.json into an empty working directory. Use Windows x64 CPython 3.12 with pefile, Windows Installer, 7-Zip, LLVM and the repository's QEMU test dependencies. Check the original vendor MSI using vendor.ps1 and inspect_input.py. Point fixtures.py at the independently built development reader to produce a fresh single-tool MSI. Run rebuild.py with the worker source directory and pinned libx86emu checkout. Run media.py and base.py from the Engacer source checkout with its original build artifacts. Invoke trial.py from the same directory three times, each time passing a branch name (valid, invalid, repeat) and the original Firefox MSI path. The invalid branch generates the zero-filled input locally. Fresh MSI identifiers and package digests vary. Do not mix evidence from separate runs.



