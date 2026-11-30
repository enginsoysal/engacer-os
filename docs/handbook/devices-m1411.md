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

## Eject and disconnect

Finish any transfer, then choose **Eject**. Wait for the safe-to-remove
message, then unplug the device or disconnect it from the guest. If the
flush or eject fails, read the reported result before disconnecting.
To use the device again, reconnect it and select it from the current list.

![Files reports that the USB drive is safe to remove](images/m1411/usb-safe-to-unplug.png)

![USB drive list after disconnecting the tested device](images/m1411/usb-after-removal.png)

This example qualifies the named QEMU xHCI and FAT32 workflow. The
release has separate limits for physical devices, filesystem variants
and bootable USB media.

[Disks and boot](disks-and-boot.md) · [VMware storage](vmware-storage.md) · [M14.11 release scope](../releases/m1411-v0.14.11.md)
