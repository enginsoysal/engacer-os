# X36.11 · Native executable launches via ShellExecuteExW

Source ad782328f3b394ff2f8435124bddf22750838963, development ESP 149a0c26789e1fb9499bdaee71680674. Six independent QEMU boots including rejected runs, no observed 1117. No ISO.

[Rejected first trial](rejected/README.md) includes an AMD64 WAIT_TIMEOUT (258) followed by STILL_ACTIVE (259). PID 12 started before PID 11 exited. The original acceptance.py must still reject this run. The delay remains unexplained.

[Timed rerun](timed/README.md) on the same OS with timestamps in the probes checked eight children with distinct arguments, process identifiers, persisted data, exit codes and kernel events. Four requested handle waits completed in 5690 and 2740 ms for x86 and 3440 and 2450 ms for x64. No second wait was needed. 268 altered reports and two wrong topologies rejected. No guarantee of completion within ten seconds. Support here is for explicit absolute executable paths, normal show, null owner and open/default verb. No file associations or elevated verbs.

[Original children](vendor/README.md) stop before entry at SHGetFileInfoW twice per product. Run python -B verify.py in each evidence directory for offline replay.
