# Independent virtual memory round trip

Use Python 3.12 without optimization to run `python -B verify.py` from this folder. Verification requires no vendor binary. The original observation comes from a disposable QEMU guest booted with a development ESP, without a release ISO. The application was installed as an MSI in Windows Apps. The parent starts two independent Windows executables. The kernel reports both child exits and the root exit. The recorded CPU sample is for the AMD64 parent.

Each child reserves and commits 21 pages at once. The bytes on each page depend on challenge.bin and a page number. Decommitting two bytes across the boundary between pages 17 and 18, then decommitting a subrange again, must preserve both adjacent pages. The guest recommits from the original unaligned address, counts nonzero bytes and writes a new pattern. A redundant commit must keep this second pattern. FNV-1a checksums are recalculated independently. The final tests include overshoot by a single byte, zero length at an interior address, a nonzero release size, complete decommit and recommit, release and a stale address.

On AMD64 five VirtualQuery records describe the page ranges and protections. QueryInterruptTime measures a sleep against guest GetTickCount. This checks relative elapsed time only. The test makes no claims about host clock synchronization, installation of a third-party application or general application compatibility.

Negative controls change every recorded word separately, keeping both disk snapshots and their checksums consistent. Additional controls substitute runtime identity, add storage error 1117 and remove CPU evidence. The checks include kernel faults and reported I/O errors.
