# X36 starting point on the published X35 release

**Firefox installation is blocked.** This is baseline evidence, not an X36 release or acceptance claim.

The X35 ISO digest matched both the release copy and its GitHub readback. The original Mozilla Firefox Setup 160.0.1.msi, win64 en-US, 95,924,224 bytes, matched the X15 vendor SHA-256 and Mozilla SHA512SUMS record. A fresh Windows Authenticode check returned Valid for Mozilla Corporation. The original MSI is not redistributed here.

A stock QEMU installation on a blank 2 GiB sparse disk used 512 MiB RAM. A byte-matched stopped clone received only the original file in Downloads. The clone booted without ISO. A real Files double-click selected that MSI and opened Windows Apps. The task reported RunInstallNoDir at sequence 1604 with 251 argument bytes. It terminated with code 50. Windows Apps offered Stage only (control 12015), with no Install control (12003). The screenshot confirms the notice. The Stage only button was not activated. No helper execution, installation, cancellation or successful reboot of an installed app is claimed.

The stopped file catalog gained and lost no paths after the double-click. The MSI was byte-identical. Compared to the original clean installation, the only preexisting file with changed contents was the Owner first-boot preference. No product directory was created. Neither captured log contained a detected 1117 storage error.

For comparison, the archived X16 Firefox test used the identical MSI SHA-256 under the neutral filename input.msi and reported unsupported action type 3074 (x86 EXE), status 1. X35 plans an action but still prevents installation. This comparison uses saved X16 evidence, not a new execution of X16.

## Recheck

Run python -B verify.py here. It rechecks serial records, selected file, host observations, catalog and marker consistency. Seven altered observations must be rejected. Check SHA256SUMS separately. Review base/installed.png, trial/downloads.png and trial/outcome.png alongside the logs.

For fresh replay use a copy of the scripts without previous output folders. Provide the original installer from firefox-vendor.json and check it with vendor.ps1. From the pinned X35 checkout and matching release media under dist, with the repository's QEMU and Windows CPython 3.12 test dependencies available, run base.py, then trial.py with arguments consisting of the path to the vendor MSI, its SHA-256 and the word trial. Run compare.py on the stopped guest images. verify.py can then be run from the scripts directory. The scripts use local sparse disks in scratch. No production code, installer contents or guest outcomes were modified.
