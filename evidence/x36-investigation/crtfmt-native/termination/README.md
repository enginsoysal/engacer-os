# Runtime shutdown in a parent and two AMD64 child processes

A synthetic MSI runs in a QEMU development guest. Six runtime imports are verified from the generated PE table. The parent registers a TLS cleanup callback and one ordinary exit callback. It checks the sequence 0 after _c_exit, 12 after _cexit and 121 after the second _cexit. The corresponding encoded value 1321 matches the Windows reference in tests/m14/crtexitref36.c.

Two independent child processes launched via CreateProcessW register two callbacks as well as TLS cleanup. Each writes the start marker 8 to its own file. TLS detach with zero arguments appends digit 1, unexpected arguments append 9, ordinary callbacks append 2 and 3. Each callback persists the updated sequence. A return from either termination call would append 6 and exit with 94. The process using exit must leave 8132 and exit with 71. The process using _exit must leave only 8 and exit with 73. Both codes are checked against serial data and GetExitCodeProcess.

Run python -B verify.py for replay. It checks the pinned package hash, static imports, guest CPU and disk evidence and 29 changes to reports or metadata, including a simulated storage error 1117.
