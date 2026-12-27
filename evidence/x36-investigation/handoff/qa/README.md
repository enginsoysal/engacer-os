# X36.9 independent host observations

Run both commands from the tested Engacer source checkout on a host with Python 3, clang and lld-link. The scripts build only in temporary directories. The two logs record the exact input file hashes used for this run.

    python -B path/to/qa.py
    python -B path/to/command.py

## What was exercised

* qa.py extracts the actual kernel offer dispatch arm, stage broker, installation counter, launch ticket, selected setup transaction and completion functions. It links production volume6.c and SHA-256. A block adapter uses memory for the V6 device. Each normal trial formats it, reserves generation 84 after 83, and remounts it after the finish call. Python computes the expected owner hash and private setup directory independently.
* The package bytes are synthetic. The test sends an offer directly and streams a freshly compiled PE to the broker. It checks arguments, product metadata, source and payload digests, the private marker, the image pin and handoff for both architectures. Host-side writes simulate a file produced by the installer. The normal cases check its bytes and the cached image after remount. All require the temporary Installer.exe to be absent. One additional i386 case appends inert data to the test PE until the executable is 67,108,865 bytes, one byte over 64 MiB. It goes through the full offer, stage and launch handoff and completion. The cached image digest must equal a separately computed Python SHA-256. This tests staged payload size, not genuine MSI extraction or complete runtime loading. The non-publication cases cover cancellation, a child error and a modified installer before completion. The cancellation cleanup status is zero because the simulated root process already has exit 1602.
* Additional cases cover invalid PE input, missing or unterminated metadata, wrong or replaced job, busy state, incorrect user or path, changed action fields, same-length package or payload edits, shortened payload, existing root, generation advance, duplicate consumption and a failed dispatch. The handoff preserves 1023 bytes and rejects 1024 and 4096. Rejected preflight cases use explicit w8_drop18 to release the remaining review. No automatic cleanup is inferred for those cases.
* command.py separately compiles the classification expression and the i386 alias branch of start_space142. It tests a quoted executable, path separators, empty and space-sensitive arguments, command capacity and unrelated roots.
* Fourteen temporary changes to the first test's extracted production code and three to the second must each fail a specific assertion. Compilation errors do not count as rejections.

## Limits

This is a host test of selected functions. The host supplies pages, user copies, an in-memory block device, task status and launch142. The checks stop at the handoff and simulate the resulting job. The separate command test covers only the reviewed alias branch. The guest scheduler, volume mutation guard, runtime, PE instruction execution, MSI parser, desktop click, real disk persistence and power loss were not exercised. These results do not demonstrate installation of a third-party application. No ISO was built or booted for this test.

