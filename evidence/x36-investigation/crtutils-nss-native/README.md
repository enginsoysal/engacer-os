# X36.11 — CRT string, conversion and utility imports

The first QEMU probe on 0145ebd5174c887f30ca18535ac777e94c56184c exposed 104 exact character classification differences. The host default Dutch locale and explicit C locale return different masks even when both consider a character alphabetic. Run python -B rejected/rejected.py. In a separate launch on the same build the original browser reached gkcodecs.dll with twelve reported unresolved imports and exited 1. This was an isolated start with 35 original PE files plus dependentlibs.list. Run python -B isolated/verify.py.

After routing the string contract to the existing C classification functions, build dbdc7c8f125328c212238e461427f0636e619b62 passed the unchanged probe. Run python -B qa/verify.py. Ten imports checked, 1,152 output fields, 1,155 invalid observations rejected. No observed 1117. This does not certify locale switching or installation.
