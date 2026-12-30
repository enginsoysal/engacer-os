# Detached child startup in an isolated Engacer guest

A synthetic MSI installs an AMD64 parent and separate AMD64 and i386 console children. The parent requests an unsupported combination 0x18 for each target, then attempts ordinary creation, detached creation using 0x28 and detached creation with explicit inheritable pipe handles. It reads five bytes from each redirected test. No host child is started by the test binaries.

Each child records pointer width, PID, whether each standard handle is usable or exactly null, and a real stdout write. AMD64 children also attempt AllocConsole, query all three handles again and perform another write. The parent waits, obtains exit codes and saves its own report. The verifier compares guest files, process outcomes and serial events. It tests changed output fields and missing runtime and CPU evidence, plus a simulated 1117 storage error.

Run python -B verify.py for replay. This development boot does not test a browser installation or release ISO.
