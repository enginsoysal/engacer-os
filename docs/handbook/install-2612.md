# Install Engacer OS 2612.06 in QEMU

Download the ISO and the checksum from the [2612.06 GitHub release](https://github.com/enginsoysal/engacer-os/releases/tag/2612.06). Compare the published SHA-256 with the checksum of your downloaded ISO. On Windows, use Get-FileHash with SHA256 and the path to the ISO.

1. Create a disposable QEMU guest with UEFI firmware and a blank SATA disk of at least 2 GiB. The recorded test used 128 MiB of guest RAM and a 1280 × 800 display.
2. Start the guest from the ISO. Select the disposable disk in Setup, review the target and confirm installation.
3. Restart when Setup finishes. Disconnect the ISO and boot the installed disk to verify independent startup.
4. Use Start → Windows Apps for the tested installer selection route. The reported Downloads → double-click → Review problem remains open.

The [2612.06 acceptance](../milestones/2612-06.md) covers the exact ISO in QEMU. The [VMware guide](install-m1411.md) relates to earlier media. Physical USB and Secure Boot have no acceptance result for 2612.06.
