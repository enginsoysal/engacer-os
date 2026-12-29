# REJECTED. AMD64 regression timeout under concurrent QEMU load.

Run python -B rejected.py for the timeout evidence and the completed x86 check. The original verifier requires all guest reports, which are missing for AMD64. This is diagnostic evidence only.

# Independent system menu and dispatch checks

A challenge-derived class owns two visible top-level windows. Each receives an independent system menu. The caller reads the standard command IDs and the prior enabled state of Close through both windows. It appends a private command with a challenge-derived ID. It resets the first menu, checks retirement of the old handle and confirms the second is unchanged. The other window receives maximize, restore, minimize and restore via WM_SYSCOMMAND. Each transition checks the style, visibility, window rectangle and message observed by the caller procedure.

The first window invokes TrackPopupMenu with flags 0. QMP waits for the popup and painted content before sending End then Enter. pixels.py checks row text contrast, separator, final highlight and dismissal. An unchanged selection or substituted Escape is rejected. GetMessageW retrieves WM_SYSCOMMAND and DispatchMessageW invokes the private callback. The callback forwards SC_CLOSE and WM_CLOSE to DefWindowProcW. The caller checks destruction and both menu lifetimes. CPU records cover CPL3 execution, including the caller callback. This is a developer ESP check, not an ISO acceptance test or a third-party application installation.
