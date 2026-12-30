# X36.11 · Native virtual-key translation

Both clients use the same OS message queue. Posted key-down events use the consumed modifier state and ASCII key mapping. Key-up and nonprinting keys produce no character. The desktop supplies its own translated characters, so the queue recognizes the latest retrieved native key for that thread, window generation, time, virtual key and key data. See [TranslateMessage contract](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-translatemessage).

## Negative result

[First version](rejected-A/results) at 4471594e90a3cfa28203a32d752a7cd61ab908a5, development ESP ea6a8b121e9c239fb66bc4337e3f2b59ee27d4326c3416827d7a9d8d73476adf. Both AMD64 processes accepted a retired target when a reused MSG retained private state after a real key. Both i386 processes rejected it. Run rejected.py in the results directory. Each caller saw exactly one x for one physical-key simulation via QMP.

## Retest design

Revision a987ecf4401821e9deee1dde7c627ad6a2347df7 sends the x64 record through the same live-window validation as x86. The challenge, probe, controller and both test MSI packages are unchanged. The two MSI SHA-256 values are ae1a77c2d6b7cc79aa6905253fbb6c69628583d7e5a47cbd0c4ae0dfaffe4340 (i386) and 1aa5dbb2eafd98102fdeddea5d758f869b79f37e8c1318abefc89241a9db8bc7 (AMD64).

Scope excludes arbitrary delayed replay after later key events, dead keys, composition, and complete layout support.

Development ESP 64755a9d23e682c4070b26ebfd6b50d1dc30c138a74679ae1d2ce2da691bd4dc. [Key tests](keys) confirmed exactly one x per QMP key in four callers and rejected stale targets with 1400. Each ABI rejected 286 changed reports. [Regression](regression) passed. [Original setup children](vendor) still failed at USER32 UnhookWindowsHookEx with 127. Ten unresolved names remain in the static inventory. No 1117 observed in six retest boots. No ISO.
