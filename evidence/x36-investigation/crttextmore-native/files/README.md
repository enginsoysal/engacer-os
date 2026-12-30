# Real file descriptor and stream transitions

The synthetic AMD64 caller opens a path containing Greek capital omega. It writes bytes through an OS handle obtained from its CRT file descriptor. It reopens that path and reads into guarded buffers using fgets, including an incomplete line, a newline, an embedded zero, the final line without a newline and end of file.

The caller then reuses that stream through freopen in another file. It checks FILE pointer identity, descriptor number and 128 seeded bytes through Win32 writes and reads on the handles returned by _get_osfhandle. It checks missing paths, a descriptor after close and after failed reopen, a negative descriptor and a denied write in a foreign profile. The replay compares both files against independent expectations and checks that denied paths did not materialize.

Run python -B verify.py for replay. It requires the synthetic package identity, static imports, machine entry, disk evidence and 133 detected changes including simulated storage error 1117. Only this QEMU development guest was exercised.
