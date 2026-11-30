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

### Start QEMU from PowerShell

The example uses the QEMU tools and UEFI files named in the project's
pinned host configuration. Run this from the directory containing the
verified ISO. It creates a new 2 GiB image file and a private copy of
the firmware variables. It uses no physical host disk.

```powershell
$qemu = Join-Path $env:ProgramFiles 'qemu'
$iso = (Get-Item -LiteralPath '.\EngacerOS-M14STAGE11.iso').FullName
$vm = Join-Path $PWD 'engacer-m1411-vm'
if (Test-Path -LiteralPath $vm) { throw "Choose a new VM directory." }
New-Item -ItemType Directory -Path $vm | Out-Null
& "$qemu/qemu-img.exe" create -f raw "$vm/engacer.img" 2G
if ($LASTEXITCODE -ne 0) { throw "Could not create the virtual disk." }
Copy-Item -LiteralPath "$qemu/share/edk2-i386-vars.fd" -Destination "$vm/vars.fd"
$qemuArgs = @(
  '-machine', 'pc-q35-11.1', '-accel', 'tcg', '-m', '512', '-smp', '2',
  '-drive', "if=pflash,format=raw,unit=0,readonly=on,file=$qemu/share/edk2-x86_64-code.fd",
  '-drive', "if=pflash,format=raw,unit=1,file=$vm/vars.fd",
  '-drive', "if=none,id=target,format=raw,file=$vm/engacer.img",
  '-device', 'ide-hd,bus=ide.0,drive=target',
  '-device', 'qemu-xhci,id=xhci',
  '-device', 'usb-kbd,bus=xhci.0', '-device', 'usb-mouse,bus=xhci.0',
  '-net', 'none'
)
& "$qemu/qemu-system-x86_64.exe" @qemuArgs -cdrom $iso -boot order=d
```

For disk-only startup, reuse the same PowerShell variables and run
the command below after shutting down the guest. Keep the existing
`vars.fd` and `engacer.img`.

```powershell
& "$qemu/qemu-system-x86_64.exe" @qemuArgs
```

[Host tools and pins](../../tools/README.md)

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

If a physical machine shows a black screen before Engacer Setup appears,
record the exact ISO digest, machine model, firmware version, boot mode,
Secure Boot state and how the media was written. Note whether the firmware
listed the USB entry and whether any Engacer screen appeared. A successful
QEMU or VMware boot cannot establish that the same firmware, USB or
graphics path works on that physical machine. Keep any existing system disk
intact while diagnosing a boot from removable media.

## 5. Troubleshoot an installation

If the target is too small, Setup marks it ineligible. Shut down the VM
and attach a supported disposable SATA disk of at least 2 GiB. If a
target fails during writing, keep the exact ISO attached, read the
reported result and open **Details and recovery**. Resolve the storage
problem before retrying. Use the disk guide when repairing a recognized
existing installation.

The write-failure example uses a single deliberately injected I/O error
on a disposable QEMU disk. Its test verifies that Setup never reported
successful installation.

![Setup refuses a 256 MiB target](images/m1411/setup-target-too-small.png)

![Setup reports the injected disk write failure](images/m1411/setup-write-failed.png)

![Recovery and details opened after the failure](images/m1411/setup-write-failure-details.png)

[Boot and disk recovery](disks-and-boot.md)

[Use the desktop](use-m1411.md) · [Build your own distribution](distributions.md) · [Release scope](../releases/m1411-v0.14.11.md)
