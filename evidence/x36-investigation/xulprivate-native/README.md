# X36.11 — native private object descriptors

Independent AMD64 QEMU development boot 9058248553d03129c942af5f7fa372ce on 550fae6be5cb486d07c35de15b1d88d54f25e278 after correcting the API table preprocessor newline in the failed e2f61685 build. The guest constructed a 92-byte self-relative descriptor, mapping generic rights and combining explicit deny with inherited allow. It released the descriptor and rejected an invalid ACL without returning an object. Private data only. This test covers a leaf, explicit owner and group and simple allow/deny entries. No SACL, object-specific ACE or kernel authorization claim.

Replay with python -B qa/verify.py. 515 mutations rejected. No marker for 1117.
