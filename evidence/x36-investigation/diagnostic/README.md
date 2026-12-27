# X36 diagnostic experiment with the original Firefox MSI

**Installation remains blocked.** This is evidence for an unreleased diagnostic candidate. The earlier baseline is on X35. See pin.json for the exact media, build and source commit of this experiment.

The Windows x64 Firefox 160.0.1 en-US MSI is 95,924,224 bytes. Its SHA-256 matches the baseline. Its SHA-512 matches the recorded Mozilla SHA512SUMS entry. A fresh Windows Authenticode check returned Valid for Mozilla Corporation. No vendor binaries are distributed with these observations.

## Independent input inspection

* inspect_pe.py reads the CustomAction table through Windows Installer. RunInstallNoDir is action type 3074 and refers to the Binary stream WrappedExe. The script extracts that stream with 7-Zip into a temporary directory. The extracted 95,785,328-byte helper matches its previously recorded SHA-256. It was examined only as data.
* The Python PE reader and llvm-readobj independently report i386 PE32. UPX0 has characteristics 0xE0000080. UPX1 has 0xE0000040. Both request write and execute permissions. The .rsrc section is writable without execute permission. See pe.json and sections.txt.
* The host compiles parse.c against the exact candidate's include/engine/winpe32_1410.h. It calls win_pe32_parse1410 with a file reader. Parsing stops with a rejection after four reads, the last of which reads the first section at offset 488 for 40 bytes. The parser returned UPX0's characteristics in its partially read header. The section has nonzero size, 4 KiB aligned RVA 4096 and fits in the 286,720-byte mapped image. The other conditions at lines 75–76 do not reject this section. The writable and executable flag combination does.
* The guest diagnostic is a separate preview check in user/windows8/msi-plan147.c. Preview does not launch the binary. Agreement with the host loader parser is evidence for this specific diagnostic. It cannot establish that the remaining helper behavior would be supported.

## Guest test

A stock QEMU installation with 512 MiB RAM used a fresh 2 GiB sparse disk. A stopped clone with the same digest received just the original installer in Downloads. The clone booted without ISO. A Files double-click opened Windows Apps. The worker planned RunInstallNoDir and returned error 50. Windows Apps exposed Stage only and no install control. The Stage only button was not activated. See trial/downloads.png, trial/outcome.png, trial/guest.log and trial/observation.json. No helper execution, successful installation, cancellation or boot with an installed product is claimed.

The stopped file catalog gained and lost no paths after the double-click. The MSI was byte-identical. Compared to the original clean installation, the only preexisting file with changed contents was the Owner first-boot preference. No product directory was created. Neither captured log contained a detected 1117 storage error.

## How to check

Run python -B verify.py here and check SHA256SUMS separately. The offline checks compare observations and reject altered copies. The checks do not replace fresh guest execution. For fresh replay, copy only the scripts and firefox-vendor.json to a new directory. Obtain the original input from the vendor reference and check it with vendor.ps1. From the pinned checkout and matching build under dist, with QEMU and Windows CPython 3.12 test dependencies, 7-Zip and LLVM available, run inspect_pe.py and start.py, each with the path to the vendor MSI. This uses fresh local disk images in scratch. Recheck the new observations against the original pin. No production files or installer contents were modified.
