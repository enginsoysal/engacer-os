# X36.11 · CRT startup arguments

Source 987b9fb125dc84af34cec4b89526b00f281054b2, development ESP eb5447db3a68e34d6fa841ba5c156337. Four measured QEMU boots plus one incomplete attempt. No observed 1117. No ISO.

[Guest observations](arguments/README.md) verified eight child argument vectors, empty and escaped fields, terminators and environment pointers. An amd64 parent supplied two variables to both ABIs. An i386 parent still supports implicit inheritance only. Wildcard expansion returns -1 with error 50. 252 changed records rejected. The hosted splitter agreed on 4,099 round trips. X27 simulated launch checks rejected 28 mutations.

[Original helpers](vendor/README.md) stopped at msvcrt.dll!_initterm on lookup 97. Both jobs ended with code 2, neither product registered. The first Thunderbird run stopped when the harness checked for a control too early. The evidence includes the incomplete trial and a fresh run with bounded waiting. Another 30 altered records rejected. Replay with python -B arguments/verify.py and python -B vendor/verify.py.
