# SID, ACL and descriptor data on AMD64

One disposable QEMU guest from the development ESP. Its independent synthetic PE imports eight APIs through api-ms-win-security-base-l1-1-0.dll. No security descriptor was applied to any object. The caller only queries its own token. It never requests privileges or changes application permissions.

Run python -B verify.py for replay. Run python -B oracle.py on Windows to compare Windows reference values on the same input. Questions covered by the 4 KiB guest report include exact Windows binary SID representations for 47 well-known types, null and one-byte-short output queries with sentinels, a two-ACE ACL with randomized masks and refusal of a third entry, owner/group/DACL pointers and control field, invalid revision, malformed SID, standard guest profile SID, closed handle and invalid handle. The guest-specific own user SID comparison follows the /Users/Owner profile format. Windows account credentials are neither read nor stored. Domain-relative and invalid-kind refusals are scope checks for Engacer.

The verifier rehashes altered reports and tests each word independently. Its other mutations remove the reported runtime identity, insert a storage-error marker and remove CPU entry observations. This scope concerns local data construction and guest token query only. No installation qualification or ISO validation follows from it.
