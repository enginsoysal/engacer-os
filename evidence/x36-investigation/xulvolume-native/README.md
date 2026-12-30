# X36.11 — native file and process paths

Independent development boot e094220ee54655a483c742f439f2d154 on 4b518990075b8e3ac9a5b1d71ff9f4c657788b5c. Tested the single projected C: drive, device and process names, regular file paths in DOS, NT and volume-relative form. The independent AMD64 test reopened the extended DOS name, checked all 128 bytes and rejected 995 mutations. No observed 1117. Volume GUIDs, opened-name flags and physical drive enumeration are outside this implementation. Replay with python -B qa/verify.py.
