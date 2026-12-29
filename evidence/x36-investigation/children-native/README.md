# X36.11 · Child IDs, labels and checkboxes

Both builds used installed QEMU developer disks. No release ISO. Compare the linked kernel maps in rejected-layout.log and layout.log.

* Rejected f2d72d845a37d49fb3211372b4a97342683d1de0, trimmed ESP 292b55a3cfd82e0072430114c96931f21cf4fa179f7ac065534b67d7788e50de. The AMD64 guest read back the correct text while the STATIC region remained blank. BUTTON appeared only after setting the check state. Run python rejected-A/rejected.py for the rejection. Its underlying verify.py must still fail. See [dialog regression A](regression-A) and [original helpers A](vendor-A).
* Retest e802a5be16e6f9210b6b679d08ecc592fd0fbd62, trimmed ESP 818d14de3f6eb3dc6d6765b1029778553eaed2dc94947b621b71683c0185d540. Paint the built-in AMD64 controls on display and changes to their text. The first process on each architecture now changes 677 label pixels and 28 checkbox pixels, then restores the unchecked image.

[Child probes](controls) exercise GetDlgItem, GetDlgItemTextW, SetDlgItemTextW, CheckDlgButton, IsDlgButtonChecked and SendDlgItemMessageW. Tests include reused control IDs under distinct parents, truncation, invalid states, stale handles and unchanged siblings. [Modal regression](regression). These tests cover programmatic changes to standard controls. They do not prove mouse toggling, complete dialog templates, arbitrary label layouts or thread concurrency.

[Original helpers](vendor) run separately from MSI extraction. Both still stop before entry at USER32.dll!GetSystemMetrics. Run python frontier.py to reproduce the static count of 53 absent imports per helper out of 165. Binding counts do not measure installation success.

No storage error 1117 observed in twelve guest boots across A and B. B rejected 552 altered reports, 6 false topologies, 20 substituted frames and 4 changed key events.
