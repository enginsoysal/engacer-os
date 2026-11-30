# Disks, partitions and boot

## Choose the right disk operation

For a normal M14.11 installation, give the installer a blank virtual SATA
disk and follow setup. Setup prepares the selected disk. Manual partition
creation is for a different task, such as preparing a separate data disk.

## Inspect or partition a data disk

![Disk Utility on M14.11 identifying the running system disk as inspection-only](images/m1411/disks.png)

Start with a disposable second virtual disk and open **Disks**. Verify the
selected disk's capacity and controller location. An unknown filesystem label
does not establish that the disk is empty. Keep the system disk and any disk
with data you need out of this walkthrough.

1. For a blank disk, review the **New GPT** action if a table is needed.
2. Select a free-space row, open **New partition**, and choose the size and
   name. Review the selected disk, location and size before applying.
3. The created partition is unformatted. Select its row and use **Format**
   only if you intend to empty that partition. Choose FAT32 or Engine data
   where offered, then verify the disk and partition again before confirming.
4. Refresh the table and verify the row and size. Formatting is a quick
   format. Extra partitions are not automatically available in Files.

![M7.3 Disk Manager inspecting the partition table](../../evidence/M7.3/surfaces-1280x800/04-disk-manager.png)

![M7.3 partition creation dialog before applying changes](../../evidence/M7.3/surfaces-1280x800/09-create-partition.png)

The historical [Disk Manager reference](disk-manager-m71.md) describes the
review screens and supported operations in detail. These images show those
native controls on M7.3. See the [M14.11 release scope](../releases/m1411-v0.14.11.md)
for the current qualification.

## Boot from the ISO, then from disk

1. In a UEFI VM, attach the M14.11 ISO and a blank SATA disk. Start with the
   ISO attached. The graphical Welcome screen confirms setup has started.
2. Install, restart and wait for the desktop. Then power off and disconnect
   the ISO. Keep the same installed SATA disk attached.
3. Start the VM again. The installed desktop should appear without Welcome.
   If the wizard loads again, check the optical drive. If no boot disk is
   found, verify the disk is attached and the VM still uses UEFI.

![M14.11 graphical setup after starting from the ISO](../../evidence/M14/11/vmware-visual/welcome.png)

![M14.11 completion screen before restarting](images/m1411/finish.png)

![M14.11 after the second disk-only boot in VMware](../../evidence/M14/11/vmware-visual/disk-only-2.png)

The M14.11 QEMU and VMware installation tests used Secure Boot off.
Physical USB boot and physical Secure Boot remain unverified.

[Installation walkthrough and checksums](install-m1411.md)
