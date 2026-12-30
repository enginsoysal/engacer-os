# X36.11 — native xHCI device instance notifications

Build cd48d5bfac9375e5ede1c6a1f347bd6e30deea62, boot ba47a815b39013f6ba51488e7e45dddc. Independent QEMU test with two mouse insertions and removals. QMP changes, kernel ports, instance IDs, callbacks, two worker threads and V6 markers were checked together. The unsubscribed listener stopped receiving changes. Partial identifier read, stale DEVINST and repeat unsubscribe were checked. Replay python -B qa/verify.py. 81 mutations rejected, no 1117 seen.

Scope is USB device-instance notifications using periodic native inventory snapshots. Transitions shorter than the sampling interval may be missed. Other device classes and interface or handle filters are not established. The QA port checker had a naming conflict corrected without modifying the guest.
