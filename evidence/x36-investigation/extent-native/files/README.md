# Unaligned file writes and persistence

The i386 and x86-64 probes write 70 MiB plus 123 bytes and 10 MiB plus 123 bytes respectively in 262127-byte chunks. Each chunk has a host-challenge-derived body and an individual marker. A second process reopens the existing file and overwrites 119 bytes across 8 MiB, and also 64 MiB on i386. Each process closes, reopens read-only, tries a denied write and reads four independent samples.

The host checks actual V6 bytes with SHA-256 snapshots while the guest is paused, with a final check after stopping QEMU. An independent incremental generator computes both expected digests. No full-size files are included. These checks cover separate processes in one boot, not a power-loss or crash-recovery scenario.

Run python -B verify.py for replay against V6 snapshots, CPU entry samples and negative controls. Rebuild with fixtures.py and rebuild.py for xtq32 and xtq64 using Windows Python 3.12 with msilib and the repository build dependencies. watch.py expects ../extent36build.log, ../dev36, the donor snapshot and repository tools. There is no ISO. The donor disk and full CPU logs are excluded.

