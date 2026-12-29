# Independent popup menu trials

Each installed development guest launches two Windows processes with seeded IDs and two changing labels. The caller creates a four-row popup with an enabled command, a disabled command, a separator and a different enabled command. It requests a command ID from TrackPopupMenu, opens the menu again to cancel, then tests a released menu handle.

The QEMU driver waits for a visible popup and actual label pixels before each QMP input. Home selects the first entry. Down must skip the disabled entry and the separator, and Enter must return the last command ID. Escape must dismiss the next popup with no command. The replay verifies positions, highlighted rows, unchanged intervening rows, changed label regions, disappearance and error codes. It rejects a repeated selection image, an altered key, modified report words and false topology. The pixel test compares regions, without OCR.

Run verify.py without optimization using Python and Pillow. Use ENGACER_QA_BASE for the installed guest base when repeating developer boots. The supplier boundary and menu data regression are separate kits.
