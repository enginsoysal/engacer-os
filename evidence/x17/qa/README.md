# X17 · Independent QEMU observation of MSI planning

## Coverage

A planned EXE is never allowed to run in these trials. All eleven trials stop at review. The original Mozilla packages remain blocked. The positive 7-Zip control stops at the install confirmation.

| Input | Independent expected action |
| --- | --- |
| Original Firefox and original Thunderbird | RunInstallNoDir at 1604 |
| Directory path with spaces | RunInstallDirPath at 1603 |
| Directory name with spaces | RunInstallDirName at 1602 |
| Extract directory with spaces | RunExtractOnly at 1601 |
| Late property assignment | RunExtractOnly keeps the byte count captured at 1601 even after the assignment at 1605 |
| Late assignment and second EXE | RunExtractOnly at 1601, followed by CheckAfterCapture at 1606 only if the 1605 assignment took effect |
| All four conditions false | No EXE selected and no installation |
| Missing file reference | Argument formatting fails without a plan or installation |
| Malformed condition | Error with no plan or installation |
| Original 7-Zip | Review reaches the install confirmation without an EXE plan |

The host reads the real MSI tables with Python's _msi binding. Eight disposable Firefox copies preserve the executable stream. The unresolved case changes a single target to reference a missing file. The directory options use random ASCII values. The late setter is a type 51 action. The ordered trial adds a second type 3074 action conditional on the reset value. All inputs are named input.msi in the guest. The verifier uses the package-specific four-way choice and a separate simple substitution model for these known templates. It never uses the OS formatter to compute its expectations. Guest worker evidence covers action selection, sequence and argument length. Length alone cannot detect an incorrect string with the same byte count. The guest does not expose the argument strings. Actual package execution, OS privilege handling, generic MSI semantics and successful application installation are outside this result.

## Offline check

Run Python 3.12 without -O in the extracted evidence directory.

    python -B verify.py

The checker compares the empty disk digest, media pin, hashed clones, MSI hashes, guest desktop selection, controls, worker text, ordered serial events, stopped disk catalog and file hashes. It mutates observations per case and requires rejection of each. It checks files against SHA256SUMS. This consistency check cannot authenticate a wholesale replacement of the evidence or replay QEMU. Compare the screenshots with the observations independently.

## Live replay

Use the exact X17 source checkout with its matching ISO, manifest, maps, ELF files, desktop build requirements, QEMU, OVMF, LLVM and Python 3.12 on Windows x64. Inspect all scripts. Copy the Python scripts and pin.json to an empty writable directory outside the repository. Place the original MSIs in another directory as firefox.msi and thunderbird.msi. 7-Zip is expected at its standard Windows installation path or pass its executable path as the second fixtures.py argument. Run from the source checkout. Never attach physical disks.

    python -B C:/temp/x17/fixtures.py C:/temp/vendor
    python -B C:/temp/x17/run.py

The modified controls no longer have a valid publisher signature. Never run or redistribute them. The runner installs the pinned ISO on a fresh two GiB disk. Each trial copies that disk, verifies both hashes, stages one input as Downloads/input.msi with the guest stopped, boots without the ISO and double-clicks in Files through QEMU. It reads desktop controls and guest text without modifying private state during execution. Compare each new result with the original observations. Freshly generated control MSI hashes and disk hashes may differ. Check the extracted stream, action rows, before and after hashes within each run. Keep every failure.

The final stopped-disk comparison covers the active catalog and regular file bytes. Raw unused sectors and transient memory are outside its scope. The first-boot guide is dismissed during each run. The allocated_bytes field in the clone proof is filesystem bookkeeping. Hashes establish contents. Host paths, disks and MSI binaries are omitted.
