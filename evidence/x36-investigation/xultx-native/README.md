# X36.11 — native registry transaction enlistment

Independent QEMU development boot 34ef9ab2e8e633656f92be22e97d4b26 on 2bdef8a5efd0a8367ac72b6fcfa7d2ba07b35f06. Two new per-app HKCU keys with separate DWORD and binary values became visible together after commit and remained readable on cold boot. Private reads worked before commit. Rollback and handle abandonment left their payloads absent. The V6 record insert uses one catalog generation. This does not cover modifying existing keys, other resources or power cuts.

Run python -B qa/verify.py. 1,028 mutations rejected. No marker for 1117.
