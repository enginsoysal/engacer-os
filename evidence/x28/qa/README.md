# X28 independent anonymous pipe test

## What the probes measure

Four small Windows programs use ordinary Win32 imports. These are purpose-built test programs. The test does not qualify third-party installers or named pipes. The clean installation and launches run in QEMU. The stopped guest disk is used only for seeding the MSI and random input files and independently reading the output.

After the final build, fixtures.py compiles an x64 parent and x86 child, and an x86 parent and x64 child. Both pairs are packaged together in a fresh test MSI. For each pair Python generates 8,327 fresh random bytes in a separate file. Neither executable contains a copy of the input. The first cold boot installs the MSI via Files and launches the x64 parent. The second runs the x86 parent. The third checks persistence of both sets of results. No ISO is attached during these three boots.

Each parent initially creates three pipes with inheritable handles. It explicitly clears inheritance on its own request writer, reply reader and both ends of a private pipe. Only the request reader and reply writer are passed as standard handles. The parent records all six low 32-bit values and flags before closing the private writer and launching the child. In the 64-bit child the private handle is reconstructed from the high bits of the inherited input and the command-line token. The code checks that the private read returns error 6, zero bytes and an unchanged destination even though one byte is queued. After reading the payload, the child closes its own request reader and retries that read, expecting the same denial. The parent later consumes the private byte itself.

The child saves the bytes it received, sends them back and exits with the reply writer still open. To exercise waiting, the child delays for 250 guest milliseconds after writing. The parent clears its original input buffer before reading the reply and recording it on disk. A further blocking read must finish with error 109 and no bytes. The parent records the interval around that final read using GetTickCount. The interval must exceed zero but be below five seconds. This is a guest clock measurement including scheduling, not a host latency benchmark. The parent waits on the child process, checks its exit status and closes its handles.

## Evidence and reproduction

Run python -B verify.py for offline review. It compares all bytes of the seed, child receipt and reply, and matches their SHA-256 values to the disk catalog snapshots. It also checks handle flags and tokens, denials, wait duration, process IDs and exit codes against the guest logs, and checks for error 1117. Twenty in-memory changes must be rejected.

On Windows with Python 3.12 AMD64, the matching LLVM toolchain and 7-Zip, run python -B rebuild.py for the payload comparison. SHA256SUMS covers the QA directory except for itself.

For a new live run copy the Python files and probe.c to a new empty directory. From a checkout of the commit in pin.json with the M14LOCAL build under dist and the repository QEMU dependencies installed, run python -B PATH-TO/start.py. Then run verify.py and rebuild.py in the new directory. Inputs, product IDs, disk hashes and timings will differ. Preserve the fresh pin, fixture metadata, MSI and observations together. The original guest disks and temporary local paths are excluded from this publication.
