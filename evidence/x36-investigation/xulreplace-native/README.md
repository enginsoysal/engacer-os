# X36.11 — native file replacement

The original host fixture failed to link before boot. Run python -B rejected/rejected.py for the recorded failure. The corrected native catalog copy and the same MSI were tested with build 28e50a88107a88cd2e411514594241faa2636a10, boot 2b78a9aa5607071fa3ada585ca7f1dec.

Run python -B qa/verify.py. In QEMU both ReplaceFileA and W replaced files with and without backups, preserving destination creation time and replacement write time. Open destination and absent source were rejected, with bytes and timestamps checked. The verifier checked the V6 disk and a second cold boot and rejected 1,028 mutations. No error 1117 observed. Scope excludes shared-open replacement, alternate streams, write-through and sudden power loss.
