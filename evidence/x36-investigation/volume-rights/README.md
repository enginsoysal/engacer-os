# X36.11 · Native V6 file restrictions

Source 54f90dbde536dd447ce33f643a7a2bd855c29f15. Development ESP 983182bbb4858671c8b6f850eaa8d069. No ISO. No observed 1117.

[Three cold boots](editor/README.md) used the ordinary Text Editor. QA set masks through the compiled V6 implementation on a stopped disposable disk. The unrestricted file changed from 43 to 49 bytes. Denied reads and saves on two boots retained the original disk bytes. The unsaved changes remained in memory. After removing the restrictions on the stopped disk the third boot read and changed the same files. 138 altered observations rejected. Run python -B editor/verify.py.

[Earlier interrupted observations](interrupted/README.md) on f7b61874 retained generations 109 and 108 respectively. Both incomplete banks were rejected. Run python -B interrupted/verify.py. The separate host test python -B tests/m14/x36_rights.py interrupts three permission commits and tests a failed transport read. Six compiled mutations were detected.

Scope is per-file read and write restrictions. A write restriction also prevents removal and rename. File moves preserve the source slot. V6 uses a CRC-covered v4 header with EGRW0001 at offset 40 and two bits per catalog slot starting at byte 64. v3 reads as unrestricted. Do not mount protected volumes with older systems. An older reader may select a stale v3 bank. Recovery from a torn update restores the last valid generation, including that generation's permissions. No directory inheritance, per-principal ACLs, user-facing permission editor or Windows installer acceptance is claimed here.
