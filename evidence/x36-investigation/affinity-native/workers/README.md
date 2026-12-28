# X36.11 · Process affinity query

The guest probes dynamically resolve GetCurrentProcess and GetProcessAffinityMask. They check pointer-width results, canaries, rejected process handles, null outputs and inaccessible outputs in both positions. A failed operation must preserve both outputs. The valid queries run on the initial thread and on a second Windows thread with a distinct ID and separately checked return value.

For each query the caller uses CPUID leaf 1 immediately before and after the Windows API call. The test compares the initial APIC IDs with QEMU query-cpus-fast and the corresponding QOM APIC identifiers. The VM exposes two virtual CPUs. Engacer currently provides one CPU to Windows workers. These are sample points for the measured processes and threads. They cannot establish continuous placement, offline CPU behavior, or general SMP affinity support.

QEMU also records each fixed-base PE entry via an instruction-address filter computed from the independently built image. cpu.json contains the code segment and address in user mode. Full register state stays local. Run summarize.py ../dev36 --save after a new local trial to prepare these filtered records. The verifier rejects changed reports and an altered CPU topology. Process exit only establishes that the report was written.

## Procedure

These are installed donor clones, with the development ESP, three runtime files and paired build identifiers updated on the stopped guest disks. No release ISO is built or tested here. Each QEMU boot receives the package and challenge as user files. The harness opens the MSI from Files, clicks install, selects the app and runs it twice. It checks the raw files in the V6 volume during pauses and after QEMU exits. See native.json for hashes, base.json for the clean disk and pin.json for the donor build only.

Run python -B verify.py for replay. To rebuild both executables use python -B rebuild.py aff32 and python -B rebuild.py aff64 in a scratch directory with Windows CPython 3.12 AMD64, Clang, LLD and llvm-dlltool. To generate new MSIs use fixtures.py aff32 and fixtures.py aff64 with the same tools and 7-Zip. MSI identifiers will be different.

For new QEMU measurements use the source in native.json with its build dependencies, test tools and donor disk. Set PYTHONPATH to tools/build and run devkernel-long.py from the repository root with output in ../aff36build.log. This development build stops before ISO packaging. Run watch.py from the same repository root with ../dev36/esp.bin and ../../x367/qa/base containing the donor disk locator and hash. Developer clone locations must be unused. Disk images, generated MSI files and local build tools are not in the public kit.
