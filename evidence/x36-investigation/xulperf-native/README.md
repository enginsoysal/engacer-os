# X36.11 — native performance counters

Independent QEMU development boot 497a3c3d8aaa19f954e0d9becb037cca from 10cbcb00f5687942846d4f1fc8000af77f64832c. Six samples checked against global memory status. The guest touched 1,024 pages, released them, created two events and a suspended child, then closed them. The counts reflect the Engacer managed page allocator and Windows subsystem, including live process, thread and kernel handle tables. No paging file or standby cache. The commit peak combines allocator high water and observed lazy page charges. No system-wide census of user-space objects is claimed.

Run python -B qa/verify.py. 95 mutations rejected. No marker for 1117.
