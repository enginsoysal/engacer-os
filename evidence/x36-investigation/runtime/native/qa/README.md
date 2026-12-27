# X36 diagnostic ISO — independent direct x64 API trial

## Result

ISO 1f9bb269692de54b7127227e147e0e7aedf5c9e04d63218922f18a30f182b3e8 from commit 6048c26bece594e7d8686350b4f6c0975f64a560 passed all 22 direct caller checks. Firefox 160.0.1 remained blocked at RunInstallNoDir because its x86 helper requested writable executable code. No Firefox product was present. Only firstboot11-Owner.bin changed among prior files on that clone. No error 1117 was observed in the three captures. The initial desktop statistics recorded five allocation failures. Their cause was outside this test. No browser functionality or absence of other faults is claimed.

## Scope and method

This test uses the installed OS in QEMU 11.1.0, with 512 MiB of guest RAM and a clean sparse 2 GiB disk. The MSI with a single custom-built PE32+ caller and the original Mozilla MSI use separate read-back-verified clones. Neither the PE32+ caller nor Firefox was run on the Windows host. The host compiles, packages, inspects, supplies inputs to stopped disks and verifies results.

The build manifest binds the ISO to the source commit in pin.json. media.py checks every listed artifact and source digest. base.py installs from the ISO through guest UI controls. Each trial then boots from the installed disk without the ISO. Guest paths refer to the default Owner account.

### Native measurement

Files opens reader.msi by double click. Windows Apps installs it and launches the installed reader.exe. This is a new direct kernel32 import probe. It does not interpret x86 instructions or call a host conversion helper. The caller has no expected conversion results. It emits raw measurements and exits after writing and closing the report. A successful process exit does not establish correct conversion.

The 22 records in Documents/report.bin each hold the return value, GetLastError and the 16 raw buffer bytes in little-endian II16s format. SetLastError preloads a marker before each call. Successful last-error values are recorded but not graded. The verifier checks the live and stopped-disk report digests and hex, guards on either side of the advertised capacity, Unicode output against Python scalar encodings, byte counts and each failure code. The varying high/low pair is in challenge.json. All offsets are zero-based in measure.c.

### Original Firefox MSI

vendor.ps1 checks the existing Mozilla input against its Authenticode signer and pinned SHA-256 and SHA-512. firefox-vendor.json is reference metadata from the prior test protocol. The new signature observation is in vendor-check.json. firefox.py selects the original installer by double click in Files. compare.py compares the post-run catalog and file bytes to the clean base. This test checks for an explicit refusal. The verifier treats an unexpected success as a change requiring investigation.

### Recheck or reproduce

Run python -B verify.py for offline consistency checks and compare SHA256SUMS against the original evidence. The deliberate data changes are tests of the verifier. They are not mutations of the runtime. Neither serial logs nor offline content checks alone establish the origin of a capture.

To rebuild the caller, use Windows x64 CPython 3.12 and LLVM 21.1.6 with compile.py. For a fresh trial use a separate QA directory containing the scripts, measure.c, challenge.json and firefox-vendor.json only. With the pinned source checkout as working directory and matching local media in dist, run these steps using the repository test prerequisites, 7-Zip, QEMU, and the original Mozilla file supplied separately.

    python -B ../qa/media.py
    python -B ../qa/compile.py
    python -B ../qa/fixtures.py ../qa/reader.exe
    ../qa/vendor.ps1 <original-msi>
    python -B ../qa/base.py
    python -B ../qa/trial.py
    python -B ../qa/firefox.py <original-msi> 6dc28633cbd77cb1d044f339185cd467dda39397e4bcca942bfb0ddb2360c681 firefox
    python -B ../qa/compare.py
    python -B ../qa/verify.py

A fresh MSI has a new GUID and digest. Do not mix captures across trials.
