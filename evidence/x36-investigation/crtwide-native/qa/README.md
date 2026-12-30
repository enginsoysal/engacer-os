# Wide startup data in two AMD64 processes

One isolated QEMU development guest installs and launches an independent test MSI. Its PE statically imports seven runtime functions. The parent starts the same executable again through CreateProcessW with an explicitly quoted application path, a quoted argument containing a space and Greek capital omega, an empty argument and an unquoted tail. It waits for the child and records the child process ID and exit code.

Each process records the CRT process ID and GetCurrentProcessId, two application types, argument list length and agreement with GetModuleFileNameW, and environment snapshots. The parent adds a Unicode value after initialization. The child checks that inherited value, replaces it in its own environment and compares its retained startup value. The parent then checks that its value remains intact. Both processes write separate reports on the guest volume.

Run python -B verify.py for replay. The verifier checks the package hash, static imports, machine entry, guest records and serial log. It changes each report word with recalculated hashes, and separately removes runtime and CPU evidence and injects error 1117. This test covers a synthetic package and a development boot without an ISO.
