# X16 · Independent QEMU installer diagnostics

Scope is inspection at the installation boundary. None of the Windows installers was authorized to execute custom actions. The original Mozilla packages remain blocked. The positive 7-Zip control stops at the install confirmation so no application should be installed in any trial.

## Offline check

Use Python 3.12 without -O in the extracted evidence directory.

    python -B verify.py

The checker compares the empty disk digest, media pin, hashed clones, MSI hashes, guest desktop selection, controls, worker text, ordered serial events, stopped disk catalog and file hashes. It mutates ten observations per case and requires rejection of each. It checks files against SHA256SUMS. This consistency check cannot authenticate a wholesale replacement of the evidence or replay QEMU. Compare the screenshots with the observations independently.

## Independent input controls

Two unmodified English US Windows x64 vendor installers serve as baseline inputs. Obtain them from the URLs in the X15 vendor records and verify the publisher signatures. The original Firefox and Thunderbird stream hashes and architectures are checked by fresh extraction and llvm-readobj. Each original package has four action rows of type 3074 pointing to WrappedExe.

Three disposable copies of the original Firefox package exercise different conditions at the same guest filename. The Python _msi binding edits the Binary table in transaction mode. The x64 control replaces the launcher with the original 64-bit core/default-browser-agent.exe extracted from Firefox. The invalid control replaces the PE signature with XX followed by two zero bytes. The missing control removes the WrappedExe row. 7-Zip re-extracts the resulting streams before they are compared with the supplied bytes. The copies are intentionally modified, do not have valid publisher signatures, and must never be executed or distributed. Only the original two vendor packages and the original 7-Zip package count as unmodified inputs.

## Live replay

Use the exact X16 source checkout with its matching ISO, manifest, maps, ELF files, desktop build requirements, QEMU, OVMF, LLVM including llvm-readobj and Python 3.12 on Windows x64. Inspect all scripts. Copy the Python scripts and pin.json to an empty writable directory outside the repository. Place the original MSIs in another directory as firefox.msi and thunderbird.msi. 7-Zip is expected at its standard Windows installation path or pass its executable path as the second fixtures.py argument. Run from the source checkout. Never attach physical disks.

    python -B C:/temp/x16/fixtures.py C:/temp/vendor
    python -B C:/temp/x16/run.py

The runner installs the pinned ISO on a fresh two GiB disk. Each trial copies that disk, verifies both hashes, stages one input as Downloads/input.msi with the guest stopped, boots without the ISO and double-clicks in Files through QEMU. It reads desktop controls and guest text without modifying private state during execution. Compare each new result with the original observations. Freshly generated control MSI hashes and disk hashes may differ. Check the extracted stream, action rows, before and after hashes within each run. Keep every failure.

The final stopped-disk comparison covers the active catalog and regular file bytes. Raw unused sectors and transient memory are outside its scope. The first-boot guide is dismissed during each run. The allocated_bytes field in the clone proof is filesystem bookkeeping. Hashes establish contents. Host paths, disks and MSI binaries are omitted.
