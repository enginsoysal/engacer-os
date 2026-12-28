# X36.11 · CRT thread lifetime

Source 79b31572fd6e076533a1e5b3a6b80f0e88d23823, development ESP f922c0d70e8272751609659413cfedc9. Four QEMU development boots, no observed 1117. No ISO.

[Worker tests](workers/README.md) verified two real workers in each of four processes, distinct IDs, argument transfer, STILL_ACTIVE, event release, normal return and explicit _endthreadex. Invalid launch options failed without starting a worker and stale handles failed with error 6. 106 altered observations or topologies rejected. The hosted X24 test separately detected 21 compiled mutations. Only default creation is covered on both architectures. The i386 path still refuses suspended creation and security attributes and does not provide complete CRT errno semantics.

[Original helpers](vendor/README.md) stopped at msvcrt.dll!_except_handler3 on lookup 87. Both jobs ended with code 2, neither product registered. Another 30 altered records rejected. Replay with python -B workers/verify.py and python -B vendor/verify.py.
