# X36.11 — native file DACL by handle

Development build ac7a508c9341f77d486f26b877eb3653632d9be8, boot 33ec5a7062dec317bfe2e7a30f3791d2. Run python -B qa/verify.py. Independent QEMU measurements found 72 matching fields and rejected 263 mutations. V6 permission bits changed from 0 to 3 to 0 across three catalogue generations. Separate read-control and write-DACL grants were checked. New data opens failed with error 5 under denial. Content stayed byte-identical across all states, and 128 bytes were read back. No 1117 seen.

Scope is the existing V6 representation of read and write restrictions for Everyone on native regular files. It does not preserve arbitrary ACLs. Unsupported object types, owner, group and audit requests return an explicit failure. This does not certify general Windows access-control semantics.
