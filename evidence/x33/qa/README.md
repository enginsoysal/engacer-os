# X33 independent QEMU test of update, repair and failed publication

## Scope and fixtures

These are purpose-built Windows x64 MSI packages. Meter (A) versions 1.0.0, 2.0.0 and 3.0.0 share the same product and component identifiers. Each has a different measure.exe, sample.dll and tail.dat. Peer (B) has a service executable and start and stop controllers. Its manual service uses the Windows service dispatcher and control APIs. A service running in B is the concurrent workload. This does not claim simultaneous foreground UI operations, production installer compatibility or an uninterrupted process across a reboot.

The host installs the exact ISO to a new sparse disk, compares it with a separate clone and seeds four MSIs and one random challenge document on the stopped clone. The only other deliberate host modification is removal of one registered DLL from the stopped clone for the missing-file experiment. The guest performs package operations through Files and Windows Apps.

## Procedure

1. On the first disk-only start install A v1 and B. Start B's service. Run A, then update it through the reviewed v2 package and run it again. Stop B. A creates mydata.bin during the first run. Verify its contents throughout the experiment.
2. With QEMU stopped delete only A's sample.dll from the installed disk. Compare all remaining file hashes. Start the system again, start B and run A in the damaged state. Require the missing-library result. Use Repair and check the exact DLL restored from the cached v2 package. Run A again.
3. While B continues running, review and apply the v3 package. Its final compressed block uses an invalid DEFLATE block type with a matching cabinet checksum. A preliminary run with a bad checksum alone stopped before staging. Sample the guest disk while the v3 executable and DLL are staged. Check that the v2 product is still live. Require the failed update, removal of the maintenance directory, unchanged cached installer and working v2 application. Stop B.
4. On another cold boot restart B, run A and verify the actual v2 result. Stop B and reboot once more to check disk persistence.

Each of the six runs of A uses a different 32-bit challenge. Its private DLL multiplies the challenge by 2654435761, adds the process attach count and XORs the result with a randomly generated constant. The reader writes an ordered request with its own PID, version and actual DLL result or error. B's service responds with its PID, in-memory serial counter and a calculation combining the request, service identity, sequence and a separate random constant. A saves the reply as a third file. Only a response from the right service process with the next counter value and correct arithmetic will pass. Serial logs and process slot snapshots also check service lifetime. A zero exit or UI message alone does not count as success.

## Reproduction

Run python -B verify.py for offline review and 37 negative controls that alter copies of evidence in memory. In particular, changed result records include corresponding altered file hashes and request and reply bytes. On Windows with Python 3.12 AMD64, the matching LLVM toolchain and 7-Zip, run python -B rebuild.py to reconstruct all payloads and compare them with the independently extracted packages. The checker reverses the injected block type and corresponding checksum change only in its temporary copy of the v3 cabinet and checks the original healthy cabinet digest before extraction. No corrected package is supplied to the guest.

For a new live run copy the Python files and probe.c to an empty directory. From a checkout at the pinned commit with its M14LOCAL candidate under dist and QEMU dependencies available run python -B PATH-TO/start.py. Run verify.py, rebuild.py and media.py after completion from the checkout. Random inputs, product identities and hashes will differ. Preserve the fresh pin, fixture metadata, installers, observations and serial logs together. Disk images and private host paths are excluded from publication.
