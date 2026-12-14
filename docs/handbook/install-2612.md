# Install Engacer OS 2612.14.1 in QEMU

Download the ISO and the checksum from the [2612.14.1 GitHub release](https://github.com/enginsoysal/engacer-os/releases/tag/2612.14.1). Compare the published SHA-256 with the checksum of your downloaded ISO. On Windows, use Get-FileHash with SHA256 and the path to the ISO.

1. Create a disposable QEMU guest with UEFI firmware and a blank SATA disk of at least 2 GiB. The recorded test used 128 MiB of guest RAM and a 1280 Ã— 800 display.
2. Start the guest from the ISO. Select the disposable disk in Setup, review the target and confirm installation.
3. Restart when Setup finishes. Disconnect the ISO and boot the installed disk to verify independent startup.
4. In Files, open Downloads and double-click the bundled 7z2606-x64.msi. Choose Review installer and confirm Install app. This first-run route passed on the 2612.14 ISO.
5. In Windows Apps, open **Installed apps**, select 7-Zip, then choose **Open app executable** and select **7zFM.exe**. In the 7-Zip file manager, open **Documents**, select a ZIP with Windows file attributes, choose **Extract** and confirm the destination. The recorded test verified the saved files and their write timestamps. Drag-and-drop remains unqualified.

The [2612.14.1 acceptance](../milestones/2612-14-1.md) covers the exact ISO in QEMU. The [VMware guide](install-m1411.md) relates to earlier media. The raw USB image also reached Setup in QEMU. See the [Dell retest instructions](../milestones/2612-13.md#physical-dell-retest) for numbered diagnostics. Secure Boot has no acceptance result for 2612.14.1.
