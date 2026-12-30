# Heap failure callbacks in AMD64 Engacer

This is a synthetic MSI installed and started in a QEMU development guest. The caller imports five heap functions and one runtime function from their named contracts. It registers a callback that records requested sizes and alternates between requesting a retry and declining it. The guest allocator has a per-request ceiling. Requests above 25 MiB deliberately exceed it. This is a guest behavior test without a claim about available memory in Windows.

The first failure uses disabled callbacks. The next three use enabled callbacks and must produce six recorded events with the exact requested sizes. The caller verifies the old allocation after failed growth, checks 12,291 zero bytes after a small calloc and checks the original seeded bytes after successful growth. It disables callbacks again before the final failure and verifies the returned handler pointer.

Run python -B verify.py for replay. It checks hashes, imports, CPU entry, serial and disk evidence and rejects modifications to each of 64 report words plus missing runtime metadata, missing CPU data and an injected 1117 storage error.
