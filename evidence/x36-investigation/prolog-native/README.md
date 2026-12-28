# X36.11 · Compiler exception frame setup

Source 7056154fc11d7c05cc9cea47a4458144a311ce78, development ESP 835154d1e3073b54daa414cb595ce9c9. Four QEMU development boots, no observed 1117. No ISO.

[Guest observations](frames/README.md) include nested frames compared with local Windows, real exception delivery to inner and outer registrations, restoration and subsequent top-level delivery. AMD64 does not export this i386 entry. 72 changed records and two incorrect topologies rejected. The X26 simulated regression rejected 23 mutations. C++ catch matching remains open.

Both [original helpers](vendor/README.md) reached 106 requests and stopped at msvcrt.dll!__CxxFrameHandler. Neither installed. 30 altered records rejected. Replay with python -B frames/verify.py and python -B vendor/verify.py.
