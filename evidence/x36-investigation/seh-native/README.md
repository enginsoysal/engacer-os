# X36.11 · Native SEH3 scope dispatch

Source cf9af20341fde2138b96e8ab06e1ecec25f7c9a8, development ESP 646772968f65313fa35b50f32312476d. Four QEMU development boots, no observed 1117. No ISO.

[Scope tests](scopes/README.md) verified compiler-generated i386 filters, finally and except bodies, passing to the top-level filter and subsequent resumption. Observed sequences 4126, 45126, 4236 and 4126. An inactive registration returned ContinueSearch. On amd64 the legacy symbol remains absent (127) and the standard filter resumed. This does not establish support for nested faults during dispatch, all cross-frame unwinds or C++ catch matching. 192 altered records or topologies rejected. The hosted dispatch simulation detected 25 compiled mutations.

[Original helpers](vendor/README.md) stopped at msvcrt.dll!wcsncpy on lookup 88. Both jobs ended with code 2, neither product registered. Another 30 altered records rejected. Replay with python -B scopes/verify.py and python -B vendor/verify.py.
