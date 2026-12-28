# X36.11 · CRT command line data exports

Source 94792342e8a19ad35c35272baab4214251c021c6, development ESP 92beaede28b0e2581aadbc3c2179c545. Four QEMU development boots, no observed 1117. No ISO.

[Guest observations](commands/README.md) measured eight child processes in all four ABI directions. The ANSI and wide pointer exports referenced the actual quoted command, could be changed by the caller and remained isolated between processes. 182 altered records or topologies rejected. The hosted X26 simulation with the original FASM fixture detected 23 compiled mutations. It includes the newly required SEH translation unit.

[Original helpers](vendor/README.md) stopped at msvcrt.dll!__getmainargs on lookup 96. Both jobs ended with code 2, neither product registered. Another 30 altered records rejected. Replay with python -B commands/verify.py and python -B vendor/verify.py.
