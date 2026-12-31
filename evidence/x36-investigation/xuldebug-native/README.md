# X36.11 — native debug messages

Independent QEMU development boot c8cb9bb02dd5e02ecdba7979126ac151 on 191552fed85f12ef43015896f6df074d20d249be. The opt-in kernel diagnostics subscriber received the ANSI and UTF-16LE payloads separately from stdout. This replaces the previous empty wide implementation and adds the narrow API. The kernel reports no subscriber on ordinary builds. No external debugger or non-tracing profile tested here.

Replay with python -B qa/verify.py. Ten serial records, last error, process, thread and redirected output checked, 519 mutations rejected. No marker for 1117.
