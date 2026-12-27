# X36 diagnostic ISO — Firefox review, Stage only and removal

## Result

The exact diagnostic ISO 12b61e1050da752d45e7e0b3297f7414a6d7a0bd32098b8b63cab83818ff601e from commit 6046193f117346fd83f69ed40dd2b1815c40c733 completed a clean installation. The original Mozilla MSI opened in Files. Engacer still refused installation at RunInstallNoDir because the x86 helper requested writable executable code.

The action name, Binary key, order 1604, package and stream hashes, product root and all 251 expanded bytes plus terminator matched the reference both before and after the staging click. The one staged helper matched all 95,785,328 bytes of Binary.WrappedExe. Removal cleared the observed metadata and deleted the helper. No Firefox product was present. A generation counter and directories remained. The installer and desktop logs showed no storage error 1117. Twenty deliberately altered evidence cases were rejected.

## Method

The test starts with the ISO in pin.json on a blank 2 GiB sparse disk, 512 MiB of guest RAM and QEMU TCG. The base disk contains no Windows product or MSI. The launcher checks the base and clone digests, copies the signed Mozilla MSI to the stopped clone, then boots from that disk without the ISO. Guest paths refer to the default Owner account.

Files opens the original Firefox 160.0.1 MSI by double click. The desktop receives ordinary pointer events for Stage only and removal. At review, stage and cleanup the VM is paused briefly for a read-only observation of the guest volume and the specific stage18 fields from the installed kernel map. No guest code or data is patched. Disk and metadata changes result from guest execution.

The independent reference uses the pinned Mozilla SHA-512 entry and Authenticode signer. Windows Installer reads the MSI database without running the installer. The selected action comes from CustomAction and InstallExecuteSequence. The expected 251 UTF-8 bytes come from substituting nine Property values into the 422-byte target. The check compares all 251 bytes plus the terminator with the guest snapshot before and after the staging click. The signed package contains Binary.WrappedExe. 7-Zip extracts that stream on the host. The capture checks byte equality with the staged file and records its SHA-256 and length. No helper binary is distributed here.

The verifier expects one failed review job with status 50 and no product, no temporary file before consent and a single temporary helper during staging. Removal must leave no helper and clear the observed metadata. A persistent installation-generation counter and parent directories are expected by design. This is logical removal from the catalog. No forensic erasure or browser execution is claimed.

## Replay

Run python -B verify.py for offline consistency checks and compare SHA256SUMS separately. Intentional changes to observations test the verifier. These checks do not substitute for running the guest.

For a new trial use a separate QA directory containing the scripts and firefox-vendor.json only. Supply the original Mozilla installer separately. Run from the source checkout with the matching build in dist and the repository test prerequisites, CPython 3.12 x64 on Windows, QEMU 11.1.0 and 7-Zip.

    ../qa/vendor.ps1 <original-msi>
    python -B ../qa/reference.py <original-msi>
    python -B ../qa/media.py
    python -B ../qa/base.py
    python -B ../qa/firefox.py <original-msi> 6dc28633cbd77cb1d044f339185cd467dda39397e4bcca942bfb0ddb2360c681 firefox
    python -B ../qa/verify.py
