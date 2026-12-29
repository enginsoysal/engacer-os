# X36.11 · Restoring native window procedures

Both builds used installed QEMU developer disks. Compare rejected-layout.log with layout.log.

* Rejected 410d172eb2dd981b3e22905ab2492a40cc3d557a, trimmed ESP 0fc39bc976cdb89d05dfd0c948b7e25b39712bad89e74f9db4797ad6aa6f8028. On AMD64 the callback ran, then after restoration the built-in control treated the application message 0x8029 as a missing control operation and terminated the process. Both attempts repeated the first input because the process never completed its report. Run python rejected-A/rejected.py for the rejection. See [clipboard regression A](regression-A) and [original helpers A](vendor-A).
* Retest ca9b253aba5d0585fb32adcf70e6cc745d086035, trimmed ESP 582617511ec325b12f3df428a2ff279985f6968f5cae2c2c8e2008f58d1855e7. Built-in controls now pass the [application-private message range](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-app) to default handling after the caller forwards or removes its procedure. Unsupported standard control operations retain their error paths.

[Independent procedure tests](callbacks) reuse the same inputs. User-mode traces show the caller callback. Pixel checks measure progress from 32 to 69 and 22 to 84 across replacement and restoration on each architecture. Negative checks reject altered reports and replayed frames. [Clipboard regression](regression). This covers same-thread subclassing of a progress control and selected window data. It does not establish general class registration, inter-thread dispatch or complete default message handling.

[Original helpers](vendor) stop before entry at USER32.dll!LoadCursorW. Run python frontier.py for 34 missing static bindings of 165. No successful installation or final ISO.

No storage error 1117 observed in twelve guest boots across A and B. B rejected 1112 changed reports, eight pixel mutations and six false topologies.
