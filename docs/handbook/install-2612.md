# Install Engacer OS 2612.12 in QEMU

Download the ISO and the checksum from the [2612.12 GitHub release](https://github.com/enginsoysal/engacer-os/releases/tag/2612.12). Compare the published SHA-256 with the checksum of your downloaded ISO. On Windows, use Get-FileHash with SHA256 and the path to the ISO.

1. Create a disposable QEMU guest with UEFI firmware and a blank SATA disk of at least 2 GiB. The recorded test used 128 MiB of guest RAM and a 1280 × 800 display.
2. Start the guest from the ISO. Select the disposable disk in Setup, review the target and confirm installation.
3. Restart when Setup finishes. Disconnect the ISO and boot the installed disk to verify independent startup.
4. In Files, open Downloads and double-click the bundled 7z2606-x64.msi. Choose Review installer and confirm Install app. This first-run route passed on the exact ISO. The Windows Apps console test archive actions passed; graphical extraction and drag and drop remain unqualified.

The [2612.12 acceptance](../milestones/2612-12.md) covers the exact ISO in QEMU. The [VMware guide](install-m1411.md) relates to earlier media. Both the ISO and the USB image reached Setup in QEMU with the firmware loader at 5 GiB. For the pending physical retest, use the raw USB image and the procedure in the milestone's Physical USB retest section. Secure Boot has no acceptance result for 2612.12.
