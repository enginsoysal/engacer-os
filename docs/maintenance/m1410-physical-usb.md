# M14.10 physical USB boot report

On 27 November 2026 the owner reported a black screen after attempting a
physical USB boot. The owner identified a Dell Precision 7520 and reported writing both the
ISO and IMG with Rufus. The UEFI version, Secure Boot state
and exact Rufus write mode have yet to be established.
The last visible output is unknown beyond the reported black screen.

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
