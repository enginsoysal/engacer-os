# AMD64 COM2
Replay with python -B verify.py. A second emulated ISA UART is connected to a Python listener bound only to the loopback address. Wait for the caller challenge and send a different reply. DCB, timeouts, exclusive access, complete byte arrays, empty read delay and stale handle tested in QEMU only.
## Rejected observation
Run python -B rejected.py. Original receiver mistook pre-boot terminal output for the caller request, rejected that output and did not reply. This cannot measure successful serial communication. See separate retest with a desktop-readiness boundary.
