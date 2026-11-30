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

![Stock M14.11 setup welcome screen](images/m1411/setup-stock-welcome.png)

## 3. Complete all eight setup pages

### Welcome

Choose **Next** for the guided installation. **More startup options**
opens the alternate startup and recovery choices. Keep the intended virtual
disk and the matching ISO attached.

### Keyboard and display size

Choose the keyboard layout and a readable interface size. Check the preview
and continue. You can change these settings from the installed desktop.

![M14.11 setup keyboard and display-size controls](images/m1411/setup-stock-input.png)

### Choose a disk

Check the model and capacity. Select the row for your disposable SATA/AHCI
disk and wait for **Selected - ready for setup**. **Disk tools** opens
storage tools if you need to inspect the available disks. Selecting a disk
here prepares the next steps.

![M14.11 setup lists installation targets](images/m1411/setup-stock-disk.png)

![Disposable SATA disk selected and ready for setup](images/m1411/setup-stock-disk-selected.png)

### Your apps

Review the list and choose which optional native apps to include.
Required apps stay available. Software Manager can restore an optional
app from the offline package cache.

![M14.11 setup optional applications](images/m1411/setup-stock-apps.png)

### Your style

Enter a local account name of up to 31 characters. The field accepts letters,
numbers, hyphen and underscore. Choose an accent, light or dark windows, and
a wallpaper. The setup preview reflects your choices.

![M14.11 setup account and appearance](images/m1411/setup-stock-style.png)

### Review

Confirm the disk model and capacity against the virtual disk you intend
to erase. Read the whole-disk erase statement and check the account and
appearance summary. Go back to change a selection before choosing
**Install**.

![M14.11 installation review before any erase action](images/m1411/setup-stock-review.png)

### Installing

Keep the disk connected while setup writes and verifies the installation.
Wait for the Ready page.

![M14.11 writing the installation to the virtual disk](images/m1411/setup-stock-installing.png)

### Ready

After **Installation verified** appears, choose **Restart to Engacer OS**.
The boot disk stays connected for this restart. The matching ISO can remain
attached for the first start.

![M14.11 installation verified and ready to restart](images/m1411/setup-stock-ready.png)

![Installed M14.11 desktop reached from the setup restart](images/m1411/setup-stock-first-start.png)

## 4. Verify boot from the installed disk

After the desktop appears, shut down the VM, disconnect the ISO and start it
again with its SATA disk attached. The desktop should appear without the setup
wizard. Keep the ISO available if you need to repeat setup on a new blank disk.

![Installed desktop after the second disk-only boot](../../evidence/M14/11/vmware-visual/disk-only-2.png)

If setup appears again, check that the ISO is detached. If no boot disk is
found, confirm that the installed SATA disk is still attached and that the VM
uses UEFI. Physical USB boot and physical Secure Boot remain unverified.

[Use the desktop](use-m1411.md) · [Build your own distribution](distributions.md) · [Release scope](../releases/m1411-v0.14.11.md)
