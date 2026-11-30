# Inspect devices and use USB storage in M14.11

## Inspect device status

Open **Quick settings** with **Windows+A**, then select **Devices**.
The Settings inventory lists platform devices, USB counts and the active
display path. **Ready** means a provider verified a usable function.
**Limited** identifies a partial provider, such as software-only display.
**Detected** means the device was recognized in the inventory. Use
**Refresh**, **Previous** and **Next** to inspect the available entries.
The selected keyboard layout saves automatically.

![M14.11 Devices shows the actual controller, display and USB status](images/m1411/usb-hardware-inventory.png)

## Attach and open a supported USB drive

In **Files**, select **USB drives**. If the list is empty, connect the
device to the VM from the hypervisor. Check the drive name and capacity
before opening it. Select the drive and press **Enter**, or double-click.
Opening the drive leaves its filesystem and files intact.

![USB list before a storage device is attached](images/m1411/usb-before-attach.png)

![A 64 MiB USB storage image attached to the QEMU guest](images/m1411/usb-after-attach.png)

![Files after opening the USB drive](images/m1411/usb-mounted-files.png)

## Copy a file to Downloads

Select a file, then choose **Copy to Downloads**. Keep the drive connected
until the job finishes. The test copied a file from an emulated FAT32
drive and independently compared the saved bytes with the original.
Select **Downloads** in the sidebar to inspect the copy.

![A USB file selected and the import action available](images/m1411/usb-file-selected.png)

![Files reports the copy outcome](images/m1411/usb-file-copied.png)

![The USB file is present in native Downloads](images/m1411/usb-copy-in-downloads.png)

## Export a file to USB

In a native folder, right-click one of your files and choose **Copy to
USB...**. Choose the supported drive, then select a destination folder
on it. Choose **Copy here** and wait for confirmation. Export creates
a new file. If the destination already contains the name, choose a
different folder or rename the native file before trying again.

The test copied Welcome.txt to the USB root and independently verified
its bytes with a separate FAT reader after ejecting the device. It also
verified the original USB sample remained intact.

![Native file context menu with Copy to USB](images/m1411/usb-export-menu.png)

![USB drive selection for the export](images/m1411/usb-export-destination.png)

![Destination ready for the USB copy](images/m1411/usb-export-ready.png)

![Files reports the completed export](images/m1411/usb-export-completed.png)

## Eject and disconnect

Finish any transfer, then choose **Eject**. Wait for the safe-to-remove
message, then unplug the device or disconnect it from the guest. If the
flush or eject fails, read the reported result before disconnecting.
To use the device again, reconnect it and select it from the current list.

![Files reports that the USB drive is safe to remove](images/m1411/usb-safe-to-unplug.png)

![USB drive list after disconnecting the tested device](images/m1411/usb-after-removal.png)

## Read-only, unsupported or unavailable storage

A read-only drive can list readable files. The export control stays
unavailable. If a volume appears but Files refuses to open it, record
the message and verify the volume format and condition separately.
In the deliberate I/O-error example, the guest could not read sector
zero and Files exposed no usable drive.

![USB export unavailable on a read-only FAT volume](images/m1411/usb-readonly-export-disabled.png)

![Files refuses the unreadable FAT boot metadata](images/m1411/usb-malformed-volume.png)

![No usable drive surfaced after a sector-zero read error](images/m1411/usb-unavailable-after-io-error.png)

This example qualifies the named QEMU xHCI and FAT32 workflow. The
release has separate limits for physical devices, filesystem variants
and bootable USB media.

[Disks and boot](disks-and-boot.md) · [VMware storage](vmware-storage.md) · [M14.11 release scope](../releases/m1411-v0.14.11.md)
