# Install Engacer OS M14.11

Use the [current downloads and checksums](https://engaceros.brixcanvas.com/blog/downloads).
Choose the VMware starter ZIP if you use VMware, or the ISO if you already have
a QEMU environment and will supply its virtual disk and UEFI firmware.

## 1. Verify the download

Download the checksum list and compare the SHA-256 entry for the exact filename.
On Windows, run:

```powershell
Get-FileHash -Algorithm SHA256 .\EngacerOS-M14STAGE11.iso
```

For the starter, substitute `EngacerOS-M14STAGE11-VMware.zip`. If the digest
differs, download the file again before opening it.

## 2. Prepare a blank virtual disk

**VMware.** Extract the ZIP, open EngacerOS.vmx and choose **I Copied It** if
asked. The starter includes a blank SATA virtual disk and the matching ISO.

**QEMU.** Create an x64 VM with UEFI, attach a disposable blank SATA virtual
disk and mount the ISO as its optical drive. The tested VM profiles used Secure
Boot off. Keep the installation on a virtual disk you can erase.

![Engacer OS setup welcome screen](../../evidence/M14/11/vmware-visual/welcome.png)

## 3. Complete setup

1. Start the VM from the ISO and select **Next** at Welcome.
2. Choose keyboard and display size, then select the blank virtual disk.
3. Review the optional apps and appearance.
4. Check the disk name and erase confirmation on the review screen. Setup
   erases the selected disk. Continue only when it is your disposable VM disk.
5. Wait for setup to finish and restart into the installed desktop.

![Keyboard and display-size options during setup](images/m1411/keyboard.png)

![Optional native apps in setup](images/m1411/apps.png)

![Disk review screen before committing the installation](images/m1411/review.png)

## 4. Verify boot from the installed disk

After the desktop appears, shut down the VM, disconnect the ISO and start it
again with its SATA disk attached. The desktop should appear without the setup
wizard. Keep the ISO available if you need to repeat setup on a new blank disk.

![Completion screen with the restart control](images/m1411/finish.png)

![Installed desktop after the second disk-only boot](../../evidence/M14/11/vmware-visual/disk-only-2.png)

If setup appears again, check that the ISO is detached. If no boot disk is
found, confirm that the installed SATA disk is still attached and that the VM
uses UEFI. Physical USB boot and physical Secure Boot remain unverified.

[Use the desktop](use-m1411.md) · [Build your own distribution](distributions.md) · [Release scope](../releases/m1411-v0.14.11.md)
