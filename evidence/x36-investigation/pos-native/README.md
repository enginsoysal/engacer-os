# X36.11 · Placement, resizing and visibility

Both developer builds use installed QEMU disks. See rejected-layout.log and layout.log.

* Rejected b5316963710f413f67c97dd670b48d55ebaaab9a. Trimmed ESP SHA-256 d4d577b0e2f92c7408520dc52c9f41d58f1643d6f7c947e966d8a00a038babce. The AMD64 window reported correct client bounds after shrinking but the retained progress fill ended at (901,512) instead of (809,510). The second trial ended at (796,518) instead of (729,516). Run python rejected-A/rejected.py for the rejection. See [cursor regression A](regression-A) and [original helpers A](vendor-A).
* Retest 3308fc59b21b7ff6cecbabc1960a2d4c9de0dd85. Trimmed ESP SHA-256 dbb2512f62787b1de0b3029cdc820012d69f89a54787a29c050576978cd62b50. Restrict pending damage to the resized client. [Independent tests](placement) compare retained fill pixels and guest coordinates at creation, resize, move, size-only, hide and reveal. [Cursor regression](regression). Coverage is geometry-only with preserved activation and stacking order, plus ShowWindow hide and show. No general z-order or activation proof.

[Host rectangle test](resize.c) compares against a pixel mask for 82,944 cases. Compile from the source root using clang --target=x86_64-pc-windows-msvc -ffreestanding -O2 -I include -c evidence/x36-investigation/pos-native/resize.c -o resize.obj and lld-link /entry:mainCRTStartup /subsystem:console /nodefaultlib /out:resize.exe resize.obj. Run resize.exe. Exit 0 on the fix, exit 2 with the previous include/engine/paint36.h first on the include path.

[Original helpers](vendor) launch separately and stop before entry at USER32.dll!SetClassLongW. Run python frontier.py for 30 absent bindings of 165. No successful installation or final ISO.

No storage error 1117 observed in twelve guest boots across A and B. Run python placement/mutate_edge.py to reproduce rejection of eight single-pixel image changes even with matching replacement frame digests.
