# X36.11 · Silent shell deletion

Source 5689be36381985a2f4ea03f6981523481731e05a, development ESP 416130451e0bb56823262f03c658a84a. Four independent QEMU boots, no observed 1117. No ISO.

[Guest file operations](files/README.md) cover four x86 and x64 processes. Missing, wildcard, relative and write-protected inputs returned 2, 50, 87 and 5 with the aborted flag set. An independent disk reader checked the deleted tree, separate target, protected bytes and unaffected controls. 166 altered observations and two incorrect layouts were rejected. Only the tested silent permanent FO_DELETE combination (0x614) is supported here. No interactive or recycle claim.

[Child import boundary](vendor/README.md) shows two attempts each with the original Firefox and Thunderbird setup children. Both stop before entry at SHBrowseForFolderW. 32 altered observations and two wrong layouts rejected. These launches are separate from installation of either product. Run python -B verify.py in each evidence directory for offline replay.
