# Rejected AMD64 height changes

Both x86 launches have matching widths and heights. Both AMD64 runs have matching widths, with unequal visible heights (5 pixels then at least 143). The original acceptance.py rejects the AMD64 frames. verify.py requires this failure and replays x86 success. No full progress acceptance.

# Independent progress-control probes

Two Windows ABI programs link COMCTL32 ordinal 17 without a name. They look up the remaining control functions dynamically. Each program runs twice on a disposable installed development disk. The first run calls the ordinal before InitCommonControlsEx with the progress mask. The second reverses that order. Both check unsupported flags, an invalid structure size, unknown classes, WNDCLASSW boundary guards, a non-null window procedure, position readback, DestroyWindow and a repeated destroy on the stale handle. The AMD64 program requests an immediate UpdateWindow after each change. Each position is held for 5.5 guest seconds.

The first run sets 24 and 76 percent. The second uses a decreasing pair derived from the archived random challenge. QMP captures the guest screen during each launch. Consecutive identical frames are deduplicated. pixels.py looks for two chronological solid horizontal regions with equal origin, color and height, whose measured widths match the requested percentages for a common interior between 365 and 400 pixels inside a 400-pixel-wide top-level control. A one-pixel tolerance permits rounding. After destruction the region must disappear. Repeated and reversed measurements are negative controls. Checks also cover CPU mode at caller entry, file hashes, vCPU topology and deliberate report corruption. Only this narrow range of UI operations is covered.

Run python -B verify.py with Pillow to replay the archive. Regenerating fixtures requires 64-bit Windows Python 3.12, LLVM and the repository build dependencies. Run fixtures.py ctl32 and fixtures.py ctl64 in a separate copy with challenge.bin retained. MSI IDs vary. rebuild.py with the same arguments checks the archived executable hashes. sdk.c checks layouts against Windows SDK headers with Clang targeting i686-pc-windows-msvc and x86_64-pc-windows-msvc using -fsyntax-only.

For development boot, the isolated QA helper reads the exact installed kernel.map while importing the repository's UI tools. No ISO is created or tested by this probe.

The x86 QEMU CPU filters also cover the six distinct function entries listed in the first 24 bytes of controls36.bin. The live harness checks the generated control image is present in KERNEL.ELF. The archived replay validates the listed entry addresses against the recorded prefix and requires repeated CPL3 hits on all six. Raw CPU logs remain local. The hashes and decoded entry records are archived.
The x86 probe requires progress lookup to fail after the malformed registrations and before valid initialization. On the second launch both architectures require progress lookup to succeed after InitCommonControlsEx and before calling the ordinal.
