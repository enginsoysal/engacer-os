# X36.11 · Native dialog navigation and GUI waits

Source 07307db1d1fcbefcd74edb00c2086644bae3fb8e, development ESP d1e1130dcb857174c5031eb19514843006c0a79ae4ba2caa2f0a893875781672 (SHA-256). Three separate tests distinguish a delivered dialog command, a message queue wakeup, and a process reaching an idle input wait.

* The i386 dialog path shares keyboard handling between modeless and modal loops. It resolves live descendants, finds tab stops and dispatches dialog commands. Both clients use the kernel focus owner.
* MsgWaitForMultipleObjects uses the scheduler and the current thread queue. Object readiness and queue categories are distinct. The implementation retains the native 31-object limit for message waits.
* WaitForInputIdle looks up a process handle with synchronization access. Once a GUI thread enters an input wait with no pending messages, the process remembers the transition. A process without a queue returns immediately. The busy test therefore creates a queue before signaling readiness. See the [API contract](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-waitforinputidle).

The [static inventory](dllinventory.log) is separate from the operational tests. Three imports are unresolved in this build. This is not a release image or an end-to-end installation result.

[Dialog tests](dialog) rejected 380 changed reports. [Message waits](msgwait) rejected 376 and observed a real QMP keystroke. [Input idle](idle) rejected 376 and verified the child timer wake and exit. [Translation regression](regression) rejected 572. Two callers on each ABI passed each group. [Both setup programs](vendor) still failed at UnhookWindowsHookEx. No 1117 observed in ten boots.
