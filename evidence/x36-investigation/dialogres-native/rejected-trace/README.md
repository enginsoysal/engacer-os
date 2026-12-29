# REJECTED instrumentation. Wrong trace selection on i386

Run python -B verify.py for the original failure, or python -B rejected.py to check the reason. The capture requested index 23 for SetWindowTextW, but that slot is EnableWindow. The correct index is 24 on this build. See exports.log. The same guest inputs were rerun with a corrected host filter. Do not treat this kit as successful proof.

The probe posts a private message before opening the menu. Its nested event loop dispatches this message and the application changes the other window title. The QMP driver observes that change before End, then waits for actual Close selection before Enter. No follow-up key is sent if selection is missing.

The third instrumentation run also waits for the real popup handle in the focus and capture slots before End and requires visible Close selection before Enter. Guest binaries and action sequence are unchanged.

# Independent system menu and dispatch checks

A challenge-derived class owns two visible top-level windows. Each receives an independent system menu. The caller reads the standard command IDs and the prior enabled state of Close through both windows. It appends a private command with a challenge-derived ID. It resets the first menu, checks retirement of the old handle and confirms the second is unchanged. The other window receives maximize, restore, minimize and restore via WM_SYSCOMMAND. Each transition checks the style, visibility, window rectangle and message observed by the caller procedure.

The first window invokes TrackPopupMenu with flags 0. QMP waits for the popup and painted content before sending End then Enter. pixels.py checks row text contrast, separator, final highlight and dismissal. An unchanged selection or substituted Escape is rejected. GetMessageW retrieves WM_SYSCOMMAND and DispatchMessageW invokes the private callback. The callback forwards SC_CLOSE and WM_CLOSE to DefWindowProcW. The caller checks destruction and both menu lifetimes. CPU records cover CPL3 execution, including the caller callback. This is a developer ESP check, not an ISO acceptance test or a third-party application installation.
