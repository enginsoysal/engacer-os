# RegGetValueW native AMD64 comparison

Run `python -B verify.py` from this folder. The 21 input rows in cases.h correspond to host.py in order. The independent host oracle uses Windows ADVAPI32 on a new volatile registry key with a random name under the current user's Software key. The host script removes its temporary key and child before exiting. It sets only its own process environment. The guest uses a different, private application registry on a disposable disk.

Rows record status, type, returned byte count and the entire 56-byte array, including guards. Cases cover a named value, a child default through both an opened handle and a subkey, case differences, DWORD, QWORD, binary, expansion, raw expandable strings, type rejection, short buffers, size queries, zero-on-failure and missing values. Run host.py on Windows to independently check the oracle. The QEMU build uses a development ESP, without release media.
## Rejected result

Use python -B rejected.py for exact rejection replay. This run requests permission to create its own nested key. The 2 shortened REG_EXPAND_SZ results reported 16 bytes instead of 34 and retained different tails. The other 19 cases matched.
