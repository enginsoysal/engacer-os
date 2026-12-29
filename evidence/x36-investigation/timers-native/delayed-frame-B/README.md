# REJECTED. The original verifier requires immediate repaint.

Run python -B verify.py for the original failure. Run python -B rejected.py for separate diagnostics. No acceptance on the basis of a later image is claimed. In the i386 fresh launch frame 3 is byte-identical across the entire former dialog area to frames 5 and 7 taken after closing the other dialogs. Frame 2 had already lost the window record but still showed the modeless dialog. The diagnostic script freezes all absent frames through the next capture and verifies rejection.

Repeat capture using the original strict first-absent-frame verifier and the same original guest binaries.

# Independent RT_DIALOG checks

The caller PE includes a real resource, ordinary DIALOG ID 217, built by llvm-rc from resource.rc. llvm-readobj reports the compiled resource. There is one STATIC control and two buttons. Each launch checks missing ID 713, creates a modeless dialog, destroys it, then requests two modal dialogs. The user callback receives a full-width initialization parameter, reads the static and button labels, replaces the static value with challenge-derived text, reads it back and checks the owner state. It calls EndDialog with a challenge-dependent return value on WM_COMMAND. The caller checks that the modal return matches the expected result, the dialog handle is retired, the owner is re-enabled and a stale EndDialog fails.

QMP observes the actual window tree, waits for painted content and a disabled owner, then sends Enter or Escape. pixels.py checks for the modeless and both modal frames, a changed static label, button content, visibility transitions, owner state and key sequence. Negative controls substitute a stale frame and an incorrect key. CPL3 caller and callback records, report mutations and guest health are checked separately. No installation of a third-party application or ISO acceptance is claimed.
