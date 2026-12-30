# X36.11 — native AMD64 byte operations and separate launch test

QEMU development ESP 8550cc7a2c4ec65b63f43a3699c5e47c from 5de59624ac5a78590869bcaa76042aa185b8b4f4. The independent AMD64 program used both import and dynamic lookup for ntdll memcpy, memmove, memset, memcmp and RtlCompareMemory, across ten lengths with overlapping memmove cases. Run python -B qa/verify.py to check the captured results and 405 mutation controls.

The isolated Windows Apps launch on a cold disk clone verified 35 original PE files and actual user-mode execution. The runtime progressed to a delay-load failure for ADVAPI32.dll RegGetValueW, error 127, exit 0xc06d007f. The separate GetProcessMitigationPolicy lookup is still unsupported. Run python -B isolated/verify.py for the launch and 40 negative controls. Neither test reported storage error 1117. This is not a vendor MSI installation or a working browser.
