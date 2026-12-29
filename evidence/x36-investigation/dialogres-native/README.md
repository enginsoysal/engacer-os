# X36.11 · PE resource dialogs

Source 642f47c36bedcc43bae7a2682439b317c3ba50f3. Development ESP (trimmed) e73a8164d7739e4d88f7d8202a7cd29816d7e5fe81e228bbab735b2b459300e9. No release ISO.

The i386 runtime obtains the executable resource directory from its mapped PE image, reuses the bounded parser, creates the window and its child controls, delivers WM_INITDIALOG and WM_COMMAND to the caller, and restores the owner on exit. The tests cover the current executable and an ordinary dialog with STATIC and BUTTON children. They do not establish support for arbitrary DLL templates, font metrics or all control types.

* [Rejected trace](rejected-A) — run python -B rejected-A/rejected.py. The first instrument selected indices 54–56, requiring MessageBoxW and omitting GetDlgItem. This rejection concerns test instrumentation. The second run uses indices 55–57 with the same OS image.
* [Independent tests](dialogs) — compare modeless and modal frames, mutated text, owner state, Enter and Escape, callback results, a missing resource and an expired handle on i386 and AMD64. [System menu regression](regression) and [original setup children](vendor) are separate checks. Run python -B verify.py inside each accepted kit.
* [Static imports](frontier.log) — 23 of 165 absent per child. Four isolated launches stop at USER32.dll!ExitWindowsEx before entry. Neither browser was installed. Static binding counts do not measure feature completeness.

## Foreground regression and retest

The [initial corrected dialog trace](dialogs-A) and [initial vendor results](vendor-A) use the first image above. In the [concurrent](rejected-menu) and [serial](rejected-menu-B) menu checks AMD64 timed out without a completed user report. The [selection-aware probe](selection-A) waited for a highlighted row before Enter. Its successful result does not cancel the timeouts.

A [separate probe](rejected-focus) changed only the title of a second window during tracking. Both architectures switched desktop foreground from the popup parent to the second window while the popup retained its process focus and capture. The recorder subsequently failed due to variable shadowing. Only the pre-error focus readings are evidence. Run rejected.py in each rejected folder. The original timeouts did not log all focus state, so their exact cause is unproven.

In kernel/desktop/windows144.inc, every revision used to call desktop_minimize even if visibility was unchanged. For a visible window this invokes desktop_focus. Commit 4ba9d1df9f5332108f9c1cf9c629f5f822215cfa limits this call to actual state transitions. The retest uses trimmed development ESP d744cb6c271af9d6c755d950a009c036973e96b62cf30518a00803d6c50b77d1. See [title-change probe](focus), [ordinary menu](regression), [resource dialogs](dialogs) and [vendor results](vendor).

The [rejected focus trace](rejected-trace) selected EnableWindow in place of SetWindowTextW. The repeat used the corrected function. Eight accepted QEMU boots on the revised image include two launches per ABI for each GUI case and two starts of each original helper. Title changes no longer redirected input. The independent checks rejected 1940 modified reports, 24 focus mutations, 24 wrong frames or keys and eight incorrect topologies. No 1117 indication was found in the captured logs. Timed-out attempts lack a terminal status.
