# X36.11 · Per-window system menus

* Rejected b29ae08af6a341f9d29f20be0672db937c481d2b, ESP 20e73c215eca77efefabe4c524f9e8bca85234ee782daa43b42683aab64cea06. When the second root had focus, End and Enter left the first window menu unchanged on both architectures. Run python rejected-A/rejected.py for the rejection. See [class regression A](regression-A) and [original helpers A](vendor-A).
* Retest 0e10a982256cad35032ee192aac1eb1cc87b972b, ESP 1d6d65011675f12db7444aa75e9ffc60b89cde081e7ab7446b3c8277ec72867d. Tracking now requests foreground for the owner root through existing desktop ownership checks. See rejected-layout.log and layout.log for kernel identity.

[System menu tests](commands) cover separate menus, reset and cleanup, minimizing, maximizing and restoring through system commands. Four QMP trials select Close using End and Enter. The caller dispatches WM_SYSCOMMAND and receives WM_CLOSE, destroying the intended window while the second survives. [Class regression](regression). Interactive Move and Size from the menu remain disabled. The probe does not cover every flag, custom menu tracking or dynamic state after every possible command.

[Original helpers](vendor) were started separately and stop before entry at USER32.dll!EndDialog. Run python frontier.py for 26 absent static bindings of 165. No successful installation or final ISO.

No storage error 1117 observed in twelve guest boots across A and B. B rejected 1048 changed reports, eight false key or selection checks and six changed CPU topologies.
