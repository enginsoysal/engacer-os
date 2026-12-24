# Install Engacer OS X13 in QEMU

**[Engacer OS X13 · Help for missing x64 DLLs](https://github.com/enginsoysal/engacer-os/releases/tag/x13-assistance-preview)** · [ISO](https://github.com/enginsoysal/engacer-os/releases/download/x13-assistance-preview/EngacerOS-M14LOCAL.iso) · [USB image](https://github.com/enginsoysal/engacer-os/releases/download/x13-assistance-preview/EngacerOS-M14LOCAL-usb.img) · [SHA-256](https://github.com/enginsoysal/engacer-os/releases/download/x13-assistance-preview/SHA256SUMS.txt)

Use a fresh disposable disk. For a missing required x64 DLL, use Resolve dependency to review a local MSI for the affected app. You can cancel before installation. See the report for the QEMU tests and their limits. Physical USB boot and general Windows compatibility are unverified. Firefox MSI action 3074 remains unsupported.

[Report and limits](../roadmap/x13.md) · [B01–B06 and X01–X18 roadmap](../roadmap/independent-os-x64.md) · [Exact build source](https://github.com/enginsoysal/engacer-os/tree/e1c0340a22a3a0683cae9977a7cb65816e48c1a3) · [Test evidence](https://github.com/enginsoysal/engacer-os/tree/x13-assistance-preview/evidence/x13)

1. Download the ISO and SHA256SUMS.txt. Run Get-FileHash .\EngacerOS-M14LOCAL.iso -Algorithm SHA256 and compare the entire hash with the ISO entry.
2. Use a disposable UEFI QEMU VM with 512 MiB RAM and an empty SATA disk of at least 2 GiB. Keep personal disks disconnected.
3. Start from the ISO, select the blank disk and confirm Setup. Remove the ISO and boot the installed disk.
4. Double-click a supported MSI in Files to review a separate installation. For a private component, select its owner in Windows Apps and choose Add dependency. Check the target before confirming.

## Historical 2612.14.4 instructions

Download the ISO and the checksum from the [2612.14.4 GitHub release](https://github.com/enginsoysal/engacer-os/releases/tag/2612.14.4). Compare the published SHA-256 with the checksum of your downloaded ISO. On Windows, use Get-FileHash with SHA256 and the path to the ISO.

1. Create a disposable QEMU guest with UEFI firmware and a blank SATA disk of at least 2 GiB. The recorded test used 128 MiB of guest RAM and a 1280 Ã— 800 display.
2. Start the guest from the ISO. Select the disposable disk in Setup, review the target and confirm installation.
3. Restart when Setup finishes. Disconnect the ISO and boot the installed disk to verify independent startup.
4. In Files, open Downloads and double-click the bundled 7z2606-x64.msi. Choose Review installer and confirm Install app. This first-run route passed on the 2612.14 ISO.
5. In Windows Apps, open **Installed apps**, select 7-Zip, then choose **Open app executable** and select **7zFM.exe**. In the 7-Zip file manager, open **Documents**, select a ZIP with Windows file attributes, choose **Extract** and confirm the destination. The recorded test verified the saved files and their write timestamps. Drag-and-drop remains unqualified.

The [2612.14.4 acceptance](../milestones/2612-14-4.md) covers the exact ISO in QEMU. The [VMware guide](install-m1411.md) relates to earlier media. The raw USB image also reached Setup in QEMU. See the [Dell retest instructions](../milestones/2612-13.md#physical-dell-retest) for numbered diagnostics. Secure Boot has no acceptance result for 2612.14.4.
