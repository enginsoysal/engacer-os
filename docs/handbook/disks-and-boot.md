# Disks, partitions and boot

## Choose the right disk operation

For a normal M14.11 installation, give the installer a blank virtual SATA
disk and follow setup. Setup prepares the selected disk. Manual partition
creation is for a different task, such as preparing a separate data disk.

## Identify and protect the disk

Attach a disposable second SATA virtual disk and open **Disk Utility**.
The running system disk is inspection-only. Select **Next disk** and verify
the intended disk number and size. An unknown filesystem label does not
establish that a disk is empty. The example uses Disk 2, a 512 MiB test disk.

![M14.11 Disk Utility after refusing to change the protected system disk](images/m1411/system-disk-protected.png)

![M14.11 Disk Utility showing a blank second disk](images/m1411/blank-data-disk.png)

## Initialize a blank disk and create a partition

1. Choose **Initialize GPT** on the blank disk. Check the disk and operation
   in the review. Select **Change this disk**, then **Apply changes**.
2. Select the **Unallocated** row and click **Create partition**. If you skip
   selecting a row, Disk Utility asks you to select unallocated space.
3. Set the size with **−1 MiB**, **+1 MiB** or **Use all space**. Click the
   name to edit it. Select **Review** and check the sector range.
4. Choose **Cancel** to leave the disk untouched. To create the partition,
   check **Change this disk** and choose **Apply changes**. The resulting
   partition starts unformatted.

![Initialize GPT review with a separate confirmation checkbox](images/m1411/initialize-gpt-review.png)

![Apply refused before the confirmation checkbox is selected](images/m1411/initialize-refused-without-consent.png)

![The initialized disk showing unallocated space](images/m1411/initialized-gpt.png)

![Disk Utility requests an unallocated row before creation](images/m1411/create-without-free-space-selected.png)

![Partition size and name controls](images/m1411/create-size-and-name.png)

![Partition creation review with sector range](images/m1411/create-partition-review.png)

![Cancellation message after declining the creation review](images/m1411/create-cancelled.png)

![New data partition shown after applying the creation review](images/m1411/data-partition-created.png)

## Format, delete or erase

Select the partition and choose **Format**. Choose **FAT32** or **Engine
filesystem**. Verify the partition and its sector range before confirming.
A quick format initializes filesystem metadata. It does not securely wipe
previous data. Additional partitions are not automatically available in Files.

**Delete partition** reviews removal of the selected entry. **Erase disk**
reviews loss of all partitions and data on the selected disk. If unsure,
choose **Cancel**. The walkthrough demonstrates both review and cancellation
paths on the disposable disk.

![Filesystem choices before formatting the selected partition](images/m1411/format-options.png)

![FAT32 formatting review](images/m1411/format-fat32-review.png)

![The completed FAT32 partition in the disk list](images/m1411/data-partition-formatted.png)

![Delete partition review](images/m1411/delete-partition-review.png)

![Disk Utility after cancelling partition deletion](images/m1411/delete-cancelled.png)

![Whole-disk erase review warning about all partitions and data](images/m1411/erase-data-disk-review.png)

![Disk Utility after cancelling whole-disk erase](images/m1411/erase-cancelled.png)

### Engine filesystem on the installed desktop

The installed M14.11 Disk Utility shows an Engine filesystem format
choice. On the tested aligned 512 MiB data disk it opened the review and
then returned **The partition choice or size is invalid**. The installed
environment lacks the separate native-format workspace used by the
installer's Disk tools. Use the supported FAT32 path here.

![Engine filesystem format review on the second disk](images/m1411/disk-native-format-review.png)

![Installed Disk Utility refuses the Engine filesystem operation](images/m1411/disk-native-format-result.png)

### Results after deletion and erase

On a disposable disk, applying **Delete partition** removed the selected
GPT entry and exposed the space as unallocated. Applying **Erase disk**
cleared the disk's partition metadata and the disk appeared blank. These
operations change access to the data. Use a separate data sanitization
process if you need to overwrite it.

![Unallocated space after deleting the data partition](images/m1411/disk-delete-complete.png)

![Blank second disk after applying the erase review](images/m1411/disk-erase-complete.png)

## Use Disk tools from the installer

At **Choose an installation disk**, select the intended disposable disk
and open **Disk tools**. The offline panel lists its partition and free
space rows. On the test disk, **New GPT** initialized the table, and
**New partition** created an aligned 64 MiB volume. Select that partition,
choose **Format**, then **Native data**. Read the review, select the
consent checkbox and choose **Apply changes**. The tested partition
appeared as Engine after format.

![Disk tools opened in offline Setup](images/m1411/offline-disk-tools.png)

![Offline native data format review](images/m1411/offline-native-format-review.png)

![Offline Disk tools shows the formatted Engine partition](images/m1411/offline-native-format-completed.png)

### Recover one valid GPT copy

When the GPT mirrors disagree or one is damaged, the offline list can
be inspection-only. Choose **Repair GPT** and inspect the verification
status of each copy. Choose the independently known-good copy and
review before applying. In the example the primary header was damaged
on an owned QEMU disk. Disk tools used the verified backup to rebuild
the mirror, and the repaired primary checksum was independently checked.
The test exercised this panel with legacy VM firmware. It establishes
the tested GPT repair behavior with this disk image.

![Offline Disk tools reports damaged GPT mirrors](images/m1411/offline-gpt-damaged.png)

![Primary and backup GPT validation status](images/m1411/offline-gpt-choose-copy.png)

![Review before rebuilding GPT from the backup](images/m1411/offline-gpt-repair-review.png)

![The repaired GPT now shows verified mirrors](images/m1411/offline-gpt-repaired.png)

## Review boot repair or a previous system

Open **Update & Recovery**. **Repair boot files** verifies the current recovery
slot and opens a review when available. Read the operation, select **I
understand** and use **Apply recovery** only when you intend to repair the
installation. If you leave the box unchecked, the app prompts for confirmation
or cancellation. The example cancels the repair.

**Previous system** needs a complete earlier recovery slot. If none is
available, the app reports that no change was made. Keep your matching
installation ISO available for offline recovery.

![Boot repair review before confirming](images/m1411/repair-boot-review.png)

![Recovery refused without first selecting I understand](images/m1411/repair-refused-without-consent.png)

![Recovery panel after cancelling the review](images/m1411/repair-cancelled.png)

![Previous system reports that no complete earlier recovery slot is available](images/m1411/previous-system.png)

### Complete a boot-file repair

In the example, the installed system still reached the desktop. Open
**Update & Recovery**, choose **Repair boot files**, check **I understand**
and choose **Apply recovery**. Wait for the message that the verified
boot files were restored. Restart from the installed disk and reopen a
document you already had. In the test, the installed build booted with
the ISO absent and the example document retained the same SHA-256.

![Recovery consent selected before applying](images/m1411/repair-confirmed.png)

![Recovery reports that verified boot files were restored](images/m1411/repair-completed.png)

![Documents visible after the repaired disk boots independently](images/m1411/repair-disk-only-documents.png)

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


### Repair from the matching ISO

1. Attach the matching release ISO and keep the installed disk attached.
   Start the VM from the optical media. If it begins to hand off to the
   installed system, press **Escape** during the recovery prompt to open Setup.
2. On Welcome, choose **More startup options**, then **Recovery and details**.
3. Choose **Repair boot files**, select the installed disk and proceed
   to the review. Check the disk and operation before applying.
4. Wait for **Recovery complete**. Shut down the VM, detach the ISO and
   boot from the repaired installed disk.

The test used the exact release ISO and an owned QEMU copy of the installed
disk. It verified a successful maintenance operation, disk-only boot and
the unchanged bytes of an existing document. **Update boot slot** and
**Roll back boot slot** are separate choices. A rollback requires a
complete earlier slot.

![Expanded startup options on the M14.11 ISO](images/m1411/offline-startup-options.png)

![Offline Recovery and details menu](images/m1411/offline-recovery-menu.png)

![Choosing the target for offline boot-file repair](images/m1411/offline-repair-target.png)

![Offline repair review for the selected drive](images/m1411/offline-repair-review.png)

![Offline recovery reports Boot files verified](images/m1411/offline-repair-success.png)

![The repaired installation boots from disk with no ISO](images/m1411/offline-repair-disk-only.png)

### Update and roll back boot slots

Boot the matching ISO and open **Recovery and details**. Choose **Update
boot slot**, select the installed disk and review before applying. Setup
verifies the installation's current slot and writes the reviewed boot files
to the alternate slot. Wait for **Recovery complete**.

To return to an available previous slot, boot the ISO again and choose
**Roll back boot slot**. Select the same disk, review and apply. The test
used the same build throughout and independently verified slot 0 → slot 1
→ slot 0, plus disk-only boot after rollback. The sample user's document
retained its original contents during both operations.

![Offline boot slot update review](images/m1411/offline-slot-update-review.png)

![Offline boot slot update complete](images/m1411/offline-slot-update-success.png)

![Offline previous-slot rollback review](images/m1411/offline-slot-rollback-review.png)

![Offline previous-slot rollback complete](images/m1411/offline-slot-rollback-success.png)

![Installed system after rollback, booted without the ISO](images/m1411/offline-slot-rollback-disk-only.png)