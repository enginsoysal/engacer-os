# Independent message queue tests

Each disposable installed guest launches a Windows test process twice. The caller creates visible and hidden windows, posts two progress messages and a separate application message with pointer-width arguments, peeks without removal twice, and consumes messages with distinct window and number filters. It checks the MSG guards, removal state, timestamp consistency and packed point against GetMessagePos. The coordinates must fit the screen. The exact cursor location is not independently reconstructed.

Posting and even retrieving a progress message must leave the previous progress state visible. Only DispatchMessageW should change its position. QMP captures must show the exact old and new bar widths, then window destruction. The checker alters the bottom right pixel of each bar and demands rejection. The witness includes invalid flags, calls on a stale HWND, a filtered WM_QUIT and its process-chosen exit value.

Run verify.py with Python and Pillow from this evidence directory. Rebuilding the developer tests uses ENGACER_QA_BASE for the installed guest base. The companion supplier trials report their own import boundary.
