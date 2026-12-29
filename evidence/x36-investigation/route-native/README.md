# X36.11 · Local window lookup and synchronous messages

Source 7893c86287dadb9b0bb45de1dabf02c1ea935ba2, trimmed development ESP bb4323b4d6a88496b18ef1a6861c275a77d239c84e867a1b96417c1cd1ae0932.

The [independent callers](routing) create four real windows and exercise class and caption filters, immediate children and continuation, plus timeout delivery to a procedure in the calling thread. This follows the [same-queue rule](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendmessagetimeoutw). The return value reports delivery separately from the result of the callback. Four processes on i386 and AMD64 were observed in user mode. The check rejected 380 modified reports.

Scope is private windows and initial ordering, with ASCII case folding. Arbitrary Z-order changes, full Unicode folding, message-only windows and cross-process discovery are not established. Sending to a different thread and broadcasting are unsupported. No cross-thread timeout mechanism is claimed.

[Original setup children](vendor) stop before entry at USER32.dll!LoadImageW on four starts. Each still lacks 19 of 165 static bindings. [Timer regression](regression) uses the same development image. Run python -B verify.py in each kit. No ISO or complete installation.

Six independent QEMU boots, 984 altered reports rejected across the three kits. No indication of storage error 1117.
