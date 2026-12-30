# X36.11 — native PE stack capture

Development boot 4760462c25461d753e1fd70476887b58. Three actual nested return addresses compared with the independent guest fixture disassembly and unwind records, through both KERNEL32 and NTDLL. Skip, hash, input and buffer guards. Walking stops at the compatibility runtime boundary. 515 mutations rejected. No 1117 observed. Replay python -B qa/verify.py.
