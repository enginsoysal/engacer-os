# CRT exit, _onexit, _cexit and _exit on both ABIs

Each of two development QEMU guests installs a freestanding probe and starts it four times. Each process registers callbacks 1, 2 and 3. Callback 2 registers callback 4. Every callback writes its ID to a cumulative sequence on disk. A fixed per-run challenge supplies the process status for each case.

1. exit must persist 3241 and terminate.
2. _cexit must return with 3241. Calling it again must leave 3241 unchanged. A subsequently registered callback 5 must run on exit, yielding 32415.
3. _exit must bypass all three callbacks.
4. _cexit twice must leave 3241. A subsequently registered callback 5 must be skipped on _exit.

Every case checks the observed process status and matching nonzero job status. A return from either terminating function would create a forbidden returned.bin file. Run python -B verify.py for replay against V6 snapshots, CPU entry samples, guest logs and mutations. For fresh inputs use Windows Python 3.12 with msilib and the project build dependencies. Rebuild with fixtures.py and rebuild.py for exq32 and exq64. watch.py expects ../exit36build.log, ../dev36 and the original donor and repository tests. The donor disk and raw CPU logs are omitted. No ISO is used. This does not test stdio flushing, arbitrary signal handlers or OS installation.
