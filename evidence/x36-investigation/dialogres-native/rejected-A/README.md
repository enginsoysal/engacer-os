# REJECTED instrumentation. Wrong trace selection on i386

Run python -B verify.py for the original failure, or python -B rejected.py to check the reason. The capture requested export indices 54, 55 and 56. This included MessageBoxW and missed GetDlgItem. The correct three entries on this build are at 55, 56, 57. See exports.log. The same guest inputs were rerun with a corrected host filter. Do not treat this kit as successful proof.

# Independent RT_DIALOG checks

The caller PE includes a real resource, ordinary DIALOG ID 217, built by llvm-rc from resource.rc. llvm-readobj reports the compiled resource. There is one STATIC control and two buttons. Each launch checks missing ID 713, creates a modeless dialog, destroys it, then requests two modal dialogs. The user callback receives a full-width initialization parameter, reads the static and button labels, replaces the static value with challenge-derived text, reads it back and checks the owner state. It calls EndDialog with a challenge-dependent return value on WM_COMMAND. The caller checks that the modal return matches the expected result, the dialog handle is retired, the owner is re-enabled and a stale EndDialog fails.

QMP observes the actual window tree, waits for painted content and a disabled owner, then sends Enter or Escape. pixels.py checks for the modeless and both modal frames, a changed static label, button content, visibility transitions, owner state and key sequence. Negative controls substitute a stale frame and an incorrect key. CPL3 caller and callback records, report mutations and guest health are checked separately. No installation of a third-party application or ISO acceptance is claimed.
