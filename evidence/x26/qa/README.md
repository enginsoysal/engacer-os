# X26 independent standalone x86 trial

## Scope

The application is the standalone console FASM.EXE from https://flatassembler.net/fasmw17335.zip. It is an unchanged i386 PE. The distribution is a ZIP. The Intel;1033 MSI is a local QA wrapper built after the candidate, not an upstream installer. It carries the original license beside the executable. Neither the vendor archive nor the wrapped MSI is included in this evidence directory. The x64 peer is an independently compiled control program. It prints a random marker and checks the WriteFile byte count.

The tool processes data directives only. Its generated files contain seven bytes each. No generated output is executed. This exercise covers the observed command-line workloads, not other assemblers, arbitrary MSI features, graphical applications, or general Windows compatibility.

## Live procedure

1. start.py checks the commit, source hashes and generated artifacts against the manifest and pins the ISO SHA-256 and kernel build ID. fixtures.py creates two unrelated products and new randomized values after the ISO exists. Each payload is extracted independently from its MSI with 7-Zip and compared with its original bytes.
2. base.py runs the ISO installation wizard on a new 2 GiB sparse disk with 512 MiB RAM. It records the installer log and checks the stopped disk for a clean app inventory.
3. trial.py takes a verified disk clone, stages only two MSI files in Downloads and three data sources in Documents while stopped, then performs three fresh QEMU starts from that disk with no attached ISO. The UI driver uses guest control positions and normal keyboard and pointer input. It records worker output, screenshots, serial logs and paused or stopped disk catalog snapshots. Hashes of the installed payloads, license, cached MSI files and the actual output bytes are read independently from the backing disk. The four seven-byte data files are read back directly into trial/one.bin, trial/two.bin, trial/three.bin and trial/four.bin. The guest application runs without a host launcher or wrapper process.
4. The first boot installs the control and the vendor tool via Files. The installed tool runs from Windows Apps with -m 8192, an input file and a distinct output name. Inputs alpha and beta exercise db, dw and dd arithmetic. The third input contains a malformed expression. The second boot repeats all three cases using fresh destination names, runs the peer and removes the tool. A third boot checks continued removal and launches the peer again.
5. The host oracle parses the original data directives and compares the byte sequence with independent little-endian arithmetic. It checks the malformed-input diagnostic, failure and absence of an output, persistence of earlier results, removal of only the requested product and unchanged peer files. It scans serial records for storage error 1117, faults and unexpected job results. A clean run is limited to this observation window.

## Independent checks

Run python -B verify.py for offline review and eight in-memory negative mutations. Run python -B rebuild.py PATH-TO-fasmw17335.zip on Windows with Python 3.12 AMD64, LLVM and 7-Zip to compare vendor hashes and rebuild the peer. SHA256SUMS covers this evidence directory except the checksum list itself. Verify against a trusted copy before review.

For a new live run, copy the Python files and peer.c into a fresh empty directory, supply the vendor ZIP as ../x26/fasmw17335.zip relative to that directory, and run python -B PATH-TO/start.py from the pinned source checkout with its M14LOCAL build in dist and the repository test prerequisites available. New product IDs, data values, marker, disk hashes and timings are expected to differ. Preserve the resulting pin.json, fixtures.json, inputs/*.asm, base and trial evidence separately from this run. The paths in start.py and media.py are relative to the source checkout. The serial output is the harness text with terminal escapes stripped. In trial/observation.json each start and end pair indexes that boot's normalized log by character, and the worker field is the observed console buffer.
