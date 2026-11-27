# Dell Precision 7520 physical USB boot report

On 27 November 2026 the owner clarified that the physical USB attempts
used an earlier Engacer OS build. The exact build is unknown. The owner
wrote both the ISO and IMG with Rufus and reported a black screen on the
Dell Precision 7520 with Secure Boot enabled and disabled. The same
media booted in VMware according to the owner. The UEFI version, Rufus
write mode, selected boot entry and last visible output remain unknown.

The earlier physical failure does not establish the cause of the black
screen. It occurred in both reported Secure Boot states. M14.10 has
yet to be tested on this machine.

M14.10 release media is unsigned and the published qualification used
virtual machines. A virtual UEFI USB boot can verify the released image
and the virtual firmware path. Physical boot, firmware trust and display
initialization require observations on the affected machine. Secure Boot
qualification requires an EFI loader signed by a certificate trusted on
that machine, a successful boot with enforcement enabled, and a negative
test that rejects an untrusted image.

## Archived media retest

The exact released M14.10 USB image passed UEFI USB installation in QEMU
and two subsequent starts from the installed disk with the USB detached.
Secure Boot enforcement was outside that run. See the
[QEMU UEFI USB report](../../evidence/M14/10/release-qemu-uefi-usb.json).
