# X36.11 · Desktop clipboard transfer

Developer build 81aa01747fa83196c4225b09cff4f3b7674ad5f7. Trimmed ESP SHA-256 0c96d664e78d54d93664fdd6fbbd9db6fe6d82451d1d33e934797031f81de188. See layout.log for kernel identity.

[Independent clipboard tests](transfer) launch two separate Windows processes within each architecture. The second reads the previous text before publishing a different string. A QMP check of the actual Engacer desktop clipboard matched 19 UTF-8 bytes plus the terminator at revisions 3 and 5. Characters include an accent, CJK and a supplementary scalar. The verifier rejected 764 changed clipboard reports. [Global memory regression](regression).

This covers eager Unicode writes and UTF-16 plus UTF-8 reads under the Engacer ACP/OEM profile. The desktop transfer limit remains 8192 UTF-8 bytes including NUL. No claim for image formats, delayed rendering, direct x86 to x64 handoff or foreign window handles. [Original setup helpers](vendor) stop before entry at USER32.dll!CallWindowProcW. Run python frontier.py for 38 absent bindings of 165. No completed installation or release ISO.

No storage error 1117 observed in six boots. Including regressions and vendor runs, 10,392 altered reports were rejected.
