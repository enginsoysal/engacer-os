# X36.11 · Native interface identifier conversion

Source f867e44942d21ae6b2f5bd2ce3389be9f89994f7, development ESP 1f2d085e5d257526bb13f8555fee1d30. Four independent QEMU boots, no observed 1117. No ISO.

[Guest conversions](guid/README.md) include 64 calls across both ABIs, 32 random identifier conversions using eight challenge values across four processes, NULL and malformed inputs. Reference values come from Windows on the test host and an independent UUID byte-order check. 860 mutated reports and two wrong topologies rejected. The guest uses the native Engacer parser.

[Original children](vendor/README.md) each stop twice before entry at COMCTL32.dll ordinal 17 (InitCommonControls). Run python -B verify.py in each evidence directory for offline replay.

[Static inventory](frontier.log) is reproducible with python -B frontier.py at this commit. Each original child has 165 import entries. 96 are absent from the x86 table, including four common control imports, 64 USER32, eight GDI32 and 20 KERNEL32. Presence does not prove execution. The existing 4 KiB adapter page uses 238 of 251 available slots before reserved return code. This count includes private COM methods.
