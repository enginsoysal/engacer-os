# X36.11 · Timed sleep and yielding

Source 665aae878fada44c2f455777f6b32e13a3c7cb51, build 32ca0be6c64f9533de09366c97536900. Four development boots. No observed 1117. No ISO.

[Independent guest observations](timing/README.md) include a zero-duration yield, progress on another thread, two simultaneous sleeping threads confirmed from scheduler state and finite deadlines. In the four runs waits of 1247 and 1288 ms were observed as 1250/1290 and 1260/1300 ms. No claim of hard real-time guarantees. 60 altered observations rejected.

[Original helpers](vendor/README.md) reached 64 lookups and stopped at GetVersionExA, job code 2, no registration. Another 30 altered records rejected. Replay here with python -B timing/verify.py and python -B vendor/verify.py.
