# X36.11 — native process scheduling

Independent QEMU development boot fdf68997c6d7f3cab0b2c20177dfac64, commit 855101969672a47e37abc82c52758e2c806d44ef. The old constant priority query now reports the live process class. The scheduler uses weighted round robin among runnable Windows processes on the desktop worker. The guest observed 20, 40, 60, 80, 100 and 20 child iterations per 60 yields with classes Idle, Below Normal, Normal, Above Normal, High and Idle. These are counts of work under cooperative yields. No real-time class, latency or SMP guarantee.

Run python -B qa/verify.py. 515 mutations rejected. No marker for 1117.
