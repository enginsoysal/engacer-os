# X36.11 CreateEventA and CreateEventW on PE32 and PE32+

Two separately compiled freestanding callers resolve the event constructors and WaitForMultipleObjects, then reject a missing name. Each MSI is installed on its own clean installed-disk clone. Two processes per guest write distinct reports. Run python verify.py from this directory. The test replays V6 bytes, recorded guest output, actual caller entry samples, guest exit status and deliberate corruptions. The CPU trace can repeat identical entry addresses. Process IDs, exits and the two files establish separate runs.

An initially signalled anonymous A auto-reset event is paired with an unsignalled anonymous W manual-reset event. A failed wait-all must leave the first one available. Two consecutive wait-any calls then observe success and timeout. The manual-reset event must remain signalled across repeated waits until ResetEvent. Stale handles must fail with error 6.

A 128-byte random input produces a 16-letter name. CreateEventA creates a manual-reset event and CreateEventW reopens the same object with conflicting flags. The second call must report 183 and preserve the original object state. Signals and resets cross both handles. After the last close a W call creates a fresh unsignalled auto-reset event with the same name. The experiment covers same-process ASCII names. It does not establish cross-process event sharing.

Run summarize.py ../dev36 --save after a new local trial to prepare filtered CPU records. Full register state stays local. These are development ESP tests without a new ISO.
