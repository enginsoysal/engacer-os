# X34 independent QEMU interruption and recovery test

## What is measured

A fresh installation of the pinned ISO on a sparse disk is the common baseline. Three separate stopped clones are checked against its SHA-256 digest. Each receives only the same purpose-built MSI in Downloads and a four-byte random document. The installer contains one Windows x64 console program and twenty 16 KiB data files. No product files, registration data or recovery records are seeded.

The first installed-disk boot in each case double-clicks the installer in Files and confirms it in Windows Apps. The host samples CRC-checked disk catalogs or the serial log. It stops QEMU via QMP at the boundary, records block statistics, reads the catalog and its referenced file contents, and forcibly terminates this paused QEMU process without asking the guest to shut down or the monitor to quit. The second boot uses the same disk with no ISO and no intervening host writes. The third checks persistence. This simulates a VM process cut at measured boundaries. It does not simulate physical controller cache loss, arbitrary torn sectors or a physical power failure.

| Case | Required observations at the cut | Expected action |
| --- | --- | --- |
| writing | staging.bin only, cached installer, some files staged, none promoted | Preserve the interrupted tree and install again |
| promoting | transaction.bin only, some payloads still staged and others at their destinations | Recover the unpublished transaction and install again |
| ready | finalize.bin only, all 21 payloads in place, no product.bin | Verify and publish the existing installation |

The ready case uses MSI_COMMIT_READY as a trigger only. The independently read disk state determines whether the cut was actually in that window. In all cases a successful install job before the cut invalidates the run. The verifier requires the active catalog and file bytes observed after shutdown to match the paused state, then compares whole-image hashes across the restart boundary. It checks user data, original MSI, control records, transaction identity and checksums, generation, payload digests, block I/O counters and serial logs. The executable launched from Installed apps must read all twenty files and the challenge. Its output is compared with an independent unsigned 32-bit calculation over every input byte and is read back again after a cold start.

## Reproduction

Run python -B verify.py for offline review and 33 negative controls on altered evidence. Run python -B rebuild.py on Windows with Python 3.12 AMD64, the matching LLVM toolchain and 7-Zip to rebuild the program, regenerate all data files and compare each byte to the independently extracted MSI payload.

To run again copy the Python files and probe.c to an empty directory. From a checkout at the pinned commit with its M14LOCAL build under dist and the repository QEMU dependencies installed run python -B PATH-TO/start.py. Run verify.py, rebuild.py and media.py after completion from the checkout. Random inputs, product identities, timings and hashes will differ. Preserve the fresh pin, fixture metadata, installer, observations and serial logs together. Disk images and private host paths are excluded from publication.
