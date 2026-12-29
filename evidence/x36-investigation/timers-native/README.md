# X36.11 · Native user interface timers and guest session policy

Source 7608ff21b38cd48523940f2b69f5e6d5aa0ad252, development ESP (trimmed) 0099f0266b566bf10700c0422c91d9802c72b9def5bfe5c8682bb41b8bb4f036. No release ISO.

The i386 adapter shares the native deadline and message queue with AMD64. [Independent tests](timers) on both architectures observed 24 WM_TIMER deliveries including 16 user callbacks. Requested intervals ranged from 100 to 170 ms and observed deliveries from 100 to 200 ms. The probes check the receiving thread, cancellation and invalid handles. They rejected 572 altered reports. This does not establish timing guarantees under saturation.

[ExitWindowsEx](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-exitwindowsex) is restricted to denial for the isolated profile. No Windows token privileges are assigned. Kernel checks rejected logoff (5), shutdown and reboot (1314), and invalid flags (87) on each ABI. This is not a privileged shutdown broker. The desktop power path was not tested.

[Resource dialog regression](regression) and [original helpers](vendor) use the same OS image. Run python -B verify.py inside each kit. Both setup.exe children stop before entry at USER32.dll!SendMessageTimeoutW on both runs. Static imports still missing per helper: 21 of 165. No successful installation is claimed.

[Immediate capture A](delayed-frame) and [repeat B](delayed-frame-B) failed on i386. Run rejected.py in each. The window table had changed before the desktop repainted. Kernel ui144.inc removes the window, desktop session.c synchronizes the model and renders separately. The accepted observation pairs the window table and paint counter with QMP images while paused. All 199 samples including 48 intermediate captures are retained. The same pixel verifier passed at the first synchronized observation for all 12 closures, one paint later. Twelve frozen-image and four inconsistent-table mutations failed. Immediate repaint at table removal is not guaranteed. No storage error 1117 was observed.
