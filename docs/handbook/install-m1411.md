# Install Engacer OS M14.11 in a virtual machine

Use the M14.11 ISO or its matching VMware starter ZIP. Verify the file's SHA-256
against the release checksum list before installing. On Windows, use
`Get-FileHash -Algorithm SHA256 <file>`.

Use a disposable blank SATA virtual disk. Setup erases the selected disk.
For VMware, extract the starter, open EngacerOS.vmx and choose **I Copied It**
if prompted. The starter includes a blank disk and the matching ISO. For QEMU,
attach the ISO and the blank disk to an x64 virtual machine with UEFI. The
tested configurations use Secure Boot off.

Follow the setup wizard, confirm the destination disk, and restart to the
desktop. To verify disk boot, shut down, disconnect the ISO and restart with the
installed disk still attached.

Open **Windows Apps** from Start to manage installed Windows applications.
Install runtime dependencies into the app that needs them. M14.11 exercises
private x64 runtimes, components and services with the applications listed in
the release scope.

- [Release scope](../releases/m1411-v0.14.11.md)
- [QEMU installation and two disk-only boots](../../evidence/M14/11/cache-quota-boot-qemu.json)
- [VMware installation and two disk-only boots](../../evidence/M14/11/cache-quota-boot-vmware.json)
