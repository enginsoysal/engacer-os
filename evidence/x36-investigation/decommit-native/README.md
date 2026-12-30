# X36.11 — private memory decommit and recommit

Independent QEMU development boot f46048c3f225df03181f5ae8cf827161 from be1e1aec73f883c9dd8fdba522d149fa44807bf2. The test MSI launches separate i386 and AMD64 programs. Each allocates 21 pages and decommits a two-byte interval starting at offset 73727. Both intersected pages read back as zero after recommit, with neighboring data unchanged. The checks cover repeated decommit, invalid ranges, invalid release size and final release. AMD64 also queries the private allocation and compares the boot interrupt clock with elapsed ticks. The current kernel has no suspend state. No storage error 1117 observed.

Replay with python -B qa/verify.py. 387 mutations of the evidence were rejected. These are private allocations initially committed and reserved together. No claim about separate i386 reserve-only requests, arbitrary mappings, the browser installer or release media.
