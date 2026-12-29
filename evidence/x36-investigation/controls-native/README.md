# X36.11 · Native user-mode progress controls

This development series uses installed-disk QEMU boots with a development ESP. X35 remains the download. Neither original setup.exe has reached its entry point. These are isolated application launches, not full MSI installs.

## What was rejected

* [A](rejected-a) at d77e9368ba4de36a65aca33389490070ea8d51b2 returned the expected i386 values while the real compositor discarded every draw because of an empty clip. The AMD64 control also changed height after restart. [Installer observations](vendor-a).
* [B](rejected-b) at bef7971a8475f0bdcf46e28b8969e4b51ab4af37 set the client clip. Both i386 launches displayed the correct widths. On AMD64 the requested 48-pixel window was expanded to the desktop minimum of 200 after the first paint. Both runs failed the constant-height check. [Installer observations](vendor-b).
* The rejected folders retain the original failing acceptance checks. Running their verify.py succeeds only when it reproduces the rejection. Do not count those as passes.

## Scope of C

Commit 1b63e6d1ce95ccaaf9f7dedab3ff326c0a0e9bf8 separates programmatic placement of short top-level windows from interactive desktop sizing. Both ABIs use the same client height and signed range calculations. Trimmed ESP SHA-256 is 6bc6959e82c25a11affed9a02b66403e437716a5e409b2479d5037e3b7a57c4f.

The PE32 loader maps a private freestanding i386 image with RX code and separate writable state. A restricted bridge carries create, draw and destroy requests to the native compositor. COMCTL32 ordinal 17 and InitCommonControlsEx register progress controls. The i386 subset handles top-level progress windows, selected position and range messages and destruction. It lacks general class registration, child controls, a full message pump, general styles and concurrent UI guarantees. Other common-control masks are unsupported. The native desktop still enforces a minimum frame and width.

## Reproduction

From the repository root run Python 3 on math36.py and placement36.py in this folder with clang available. Those host checks compare 30,004 geometry cases and 1,100 height requests, respectively, and reject altered comparison or placement logic. The X25, X26 and X29 host logs record simulated loader regression checks during development. Their output describes the limits of each simulation. To recheck the archived guest records run each folder's verify.py. See the enclosed probe sources, manifests and QMP frames. Replay checks archived observations and does not boot QEMU. Run frontier.py for the static import inventory only. A matching export name does not imply full API coverage.


## Independent QEMU measurements

[Controls](controls) and [original helper launches](vendor) were tested on four boots of C. No 1117 indication was observed. The verifier rejected 212 modified reports and four wrong CPU topologies. The two rejected builds also ran four boots each. From this directory use Python 3 to run `controls/compare.py rejected-a rejected-b controls`. The inputs and checks remained identical apart from source identity. The six i386 exports were observed in user mode.

| ABI | First session at 24%, 76% | Second session at 80%, 23% | Fill height |
|---|---|---|---|
| i386 | 95, 300 px | 316, 91 px | 5 px |
| AMD64 | 95, 300 px | 316, 91 px | 5 px |

The original Firefox and Thunderbird children each stopped twice at COMCTL32.dll!ImageList_Create before entry. Each still lacks 91 of 165 static import bindings. No browser launch or completed X36 release is claimed.
