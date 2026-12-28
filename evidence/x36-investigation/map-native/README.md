# X36.11 · Native shared memory

Source d58e6c8855cca1a7e5ab89af577c58a4c1c788a5, development ESP 0ae1b6984c69f50053f0b9bafc0cf9cb. Four boots. No observed 1117. No ISO.

[Guest observations](views/README.md) include 768 bytes per process in four processes, overlapping views, named and anonymous sections, independent lifetime after closing handles. 1,638 altered reports or topologies rejected. The hosted allocation and scope tests separately cover failure rollback and app ownership. Committed RAM sections remain limited to 1 MiB per object. PE32 uses a 64 MiB view window, 22 generation bits and refuses security attributes and image sections. No writable file-backed mapping claim.

[Original helpers](vendor/README.md) stopped at RaiseException on lookup 74. Both jobs ended with code 2, neither product registered. Another 30 altered records rejected. Replay with python -B views/verify.py and python -B vendor/verify.py.
