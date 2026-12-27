# X35 independent QEMU acceptance

The production installer ISO, commit and build are pinned in pin.json. This independent run uses QEMU TCG, 512 MiB RAM, a new 2 GiB sparse disk, a normal install and subsequent boots from disk without the ISO. start.py and media.py check artifact sizes, artifact hashes and every listed source hash around the run. The ordinary and controlled experiments have different scope.

## Ordinary installation and removal

Three locally generated x64 MSIs contain identical PE64 readers, each paired with an eight-byte file and an HKLM Software\\Field binary Value. The random inputs and GUIDs are in fixtures.json. A1 and A2 share product ID, component ID, name, path and version. They have different file and registry bytes. B has its own identity and data at the same relative paths. The programs do not embed expected outputs.

Only these three packages were copied into Downloads on a stopped clone. Boot 1 installs A1 and B through Files and Windows Apps. The holder reads four bytes and queries the registry, sleeps and uses both handles again. Both calls succeed. Boot 2 removes A1 using the installed apps UI. B runs before reinstall. The UI installs A2 under the same ID. A2 reads the replacement bytes from both objects. B reads its original bytes. Boot 3 repeats those checks from cold start. Product receipts, checksums, private registry keys, data bytes, source MSIs, executables and independent installation generation counters are checked against stopped or paused disk snapshots.

## Separate controlled allocator experiment

Boot 4 uses a disposable byte-identical copy of the stopped boot 1 disk. There is no user-driven reinstall with an open handle in this branch. The guest runs the same A1 holder as in boot 1. After its first read pair and before the second, a local debugger requests one reservation from the installed kernel's existing app_generation1410 function. Only its reservation input changes from 0 to 1 after the observed product root is matched. The function itself writes the V6 counter, verifies it and reads it back. The debugger does not write code, disk bytes, handles, checks, status codes, output buffers or expected results. The regular receipt still describes A1 generation 1 in this isolated experiment. A fresh reader must run under generation 2 and read A1's unchanged bytes. B's generation remains 1. Ordinary replacement with new bytes is proved separately on boots 2 and 3.

The host captures the debugger observation in trial/observation.json under old.transition. This controlled case requires a local debugger operator. For replay use trial.py live on a copy of the baseline and supply the local callback reserve(guest,root) at the indicated point. Have the operator verify the pinned build and A1 path at the allocator entry, request exactly one reservation, detach and return the observed symbol, root, before and after inputs and trace. No general debugger utility is distributed here.

## How to verify

1. Run python verify.py from this directory. It independently parses disk records, checks process identity and exit against serial intervals, derives expected reads directly from each input, checks persistent state and rejects altered copies of the observations. Read verify.txt for decoded results. Serial logs and job outputs are complementary. The latter are captured by the existing desktop worker output reader and are not assumed to be printed by serial.
2. Run python rebuild.py with Windows x64 CPython 3.12, LLVM and 7-Zip. This checks the actual MSI tables and payloads and recompiles the readers. The package bytes are supplied in inputs.
3. For an independent rerun use a fresh working copy of the evidence scripts, remove prior outputs there and run python -B path/to/start.py from the pinned source checkout with its original build manifest, dist artifacts, QEMU and the repository test dependencies. New random fixtures are generated. Run the separate controlled experiment, then exports.py and verify.py. Inputs and evidence from different runs must not be mixed.

A and B in the console output are record labels, not app names. Record A has PID, bitness, ReadFile result, count, word, query status, type, length and registry word. Record B repeats A then gives the second ReadFile result, error, count, word, query status, type, length and registry word. On denial, the file count must be zero and the data buffers and registry type must keep sentinel 5ca789bd. The registry length remains four. The holder prints measured values and does not decide the verdict.

1117 monitoring covers the captured guest logs. This checks specific local functional behavior with synthetic MSI fixtures. It does not certify third-party compatibility or storage reliability under other workloads.

