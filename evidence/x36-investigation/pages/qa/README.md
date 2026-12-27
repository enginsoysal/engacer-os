# X36.1 independent QEMU observations

The tested candidate is identified in pin.json. The clean install used QEMU TCG with 512 MiB RAM and an empty 2 GiB sparse disk. Both experiments booted from separate verified copies of that installation without the ISO. start.py checked the build manifest, the source commit, all 13 artifacts and 982 source hashes before launching the tests. This is diagnostic evidence. No release or Firefox installation is claimed.

## 32-bit process

A new Intel MSI installed a freestanding i386 PE32 console program through the normal Files and Windows Apps UI. The host seeded only that package and a 128-byte random file in Documents. There was no prior report. The guest launched pages.exe from the installed application, read challenge data through ReadFile and persisted its observations in Documents/report.bin. The host exported the report from the stopped guest disk. The checker compares its bytes with both the paused post-job snapshot and the final disk. The installed PE hash must match a fresh compilation of probe.c.

The first record gives the addresses of two consecutive, separately allocated regions (64 KiB and 8 KiB), a private image section, process ID and pointer size. The other records capture observed return status, error, prior protection, lengths and data. Six little-endian DWORDs per record are decoded in verify.py. No code ran on the data pages.

* The 39 records contain eight successful protection changes, nine rejections, fourteen successful transfers, five rejected transfers and two successful releases, plus the identity record.
* The first allocation changed from read/write to read-only and back, then from read/write to execute/read and back. The reported old permissions were 4, 2, 4 and 32. The originally writable private image page changed to read-only and back. Its attempt to become executable was denied with 5.
* Requests for writable executable pages returned 87. The missing output pointer returned 998. Zero length and 32-bit address wrap returned 87. Invalid region, crossing separate allocations and a released allocation returned 487. Failed calls kept the old-permission sentinel intact. A two-byte change across a page boundary inside one allocation affected both pages.
* ReadFile writes to protected pages were independently denied with error 998, zero bytes and unchanged data. The subsequent allowed reads had to return exactly the next challenge bytes. Denied transfers therefore could not silently advance the file pointer. Adjacent pages remained writable. The neighboring allocation remained usable after release of the first.
* Four read-only QEMU monitor observations in trial/observation.json under memory show user-page write permissions for the indicated addresses and their neighbors while the application was active. Stages 1 and 2 show the first arena page without write permission. Stage 3 shows the private data page without write permission. Stage 4 shows arena writes restored. The monitor's info mem output verifies write access only. The reported execute/read flag is checked via VirtualProtect's old-protection result. No instruction execution or independent NX-bit verification is claimed.

## Original Firefox MSI

The other clone received only the original signed installer in Downloads. The Authenticode result and matching SHA-256 and SHA-512 records are supplied. The UI double-click and resulting notice are captured in firefox/downloads.png and firefox/outcome.png. The guest ended preview with error 50 and reported that the embedded x86 helper requested writable executable code. No paths were added or removed. The only modified preexisting file was the Owner first-boot preference. No storage error 1117 was detected in the three captured logs. The observed refusal is a separate regression check and cannot be counted as a browser install. The Stage only button was not activated.

## Recheck

Run python -B verify.py for the offline comparison, including the independent mapping samples and deliberate evidence mutations. Verify SHA256SUMS separately. Run python -B rebuild.py under Windows x64 CPython 3.12 with clang, llvm-dlltool and lld-link to recompile the PE and compare its bytes by SHA-256 against the installed file. The signed installer and generated test MSI are omitted. The generated test MSI hash, product identity and executable hash are in fixtures.json.

For fresh replay copy the source scripts, probe.c and firefox-vendor.json into an empty working directory. Provide 7-Zip, LLVM, QEMU and the repository's Windows test dependencies. Check the original installer with vendor.ps1, then run fixtures.py to create a fresh test MSI and random challenge. From the pinned source checkout with its original build artifacts under dist, run start.py with the original Firefox MSI path. Finally run verify.py. Fresh package IDs, hashes and challenge bytes vary. Do not mix observations between trials.

