# X36.11 — native worker lifetime

Independent QEMU development boot 211bb09cf94a96895849898d034d5a4d on 83c283eb9f56f27ae9ffbcd114b89f1e4d7ba257. One suspended and one sleeping secondary thread in the calling application. Handles opened by thread ID remained usable after source handle closure. A query-only handle could not end the worker. Wait, exit codes and a delayed observation after the original sleep were checked. Limited local rights and worker states only. No other processes used.

Run python -B qa/verify.py. 515 mutations rejected. No marker for 1117.
