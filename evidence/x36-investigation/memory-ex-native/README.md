# X36.11 · Extended memory status

Source 341f8be89e6eac0396e39de073e5296700df8695, development ESP 7f5031a4eb396110b763fe2e7c80320a. Four QEMU development boots, no observed 1117. No ISO.

[Guest observations](memory/README.md) include reservations of 1 MiB and 8193 bytes, page writes, release and invalid sizes. Available virtual bytes returned to baseline. Physical availability finished 8192 and 4096 bytes lower respectively. These samples do not establish the reason for the difference. 356 altered records and two incorrect topologies rejected. The X26 simulated regression rejected 26 mutations including checks for high words above 4 GiB.

[Both original helpers](vendor/README.md) called GlobalMemoryStatusEx. Repeated diagnostic entries expand to the same counts as before. The earlier run used the legacy memory function. The verifier documents that comparison and checks the new call separately. A crash before the next API could leave trailing repetitions unreported. Both jobs failed at OLEAUT32.dll with error 126 and exception 0xc06d007e. Neither installed. 38 altered records rejected. Replay with python -B memory/verify.py and python -B vendor/verify.py.
