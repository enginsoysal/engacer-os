# X36.11 · Streaming CopyFileW on V6

Source 2c2780fda1c0df7287dbc40a3a2d20e007d5d68e, development ESP SHA-256 bf6fc3e97b96633f7bb8d7e210b3baa92531852910d71618f65558112c8dfe40. No release ISO.

Both ABIs use the kernel's existing file objects and V6 copy-on-write path. The destination is opened without truncation before copy and byte locks cover the full 64-bit length. This removes the old 64 MiB cutoff for this call. Separate buffered writes, very large files beyond the tested size, and power failure during metadata updates are outside this result.

* [Copy probes](files) on i386 and AMD64. Each VM received a 67,121,209-byte source directly on its private volume. Only guest code made the destination. Independent V6 snapshots showed disjoint allocations and matching SHA-256 e5532ac29f2697d4461fe2bed1c3291a2628c7dd2a15296b9fc3bf81ab1529c4. Guest-created originals exercise attributes and modification time. Replacing 8,451 bytes with 285 left no old tail. Checks cover errors 80, 5, 32 and 2, retained contents and removal by another process within the same boot. Replay rejected 380 report mutations and 12 disk mutations.
* [Environment regression](regression) on both architectures.
* [Original suppliers](vendor) stop at KERNEL32.dll!GetShortPathNameW in all four starts, before the child entry points. [Static inventory](frontier.log) lists five missing bindings of 165 per child. Neither installation has completed.

Run python -B verify.py in each kit. Run python -B frontier.py here to compare the original child imports with the source and build exports.

Six independent QEMU boots. No storage error 1117 observed.
