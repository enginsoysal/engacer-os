# X36.11 · Partial painting and brush ownership

Development build a47d7ac026336039a7e43f1b4f5bfde9267f11a2. Trimmed ESP SHA-256 e317ff8a3286c6b01ed967b0797c7a8fd71bf6529192e5246aed7fe09874cecc. The kernel [segment check](layout.log) uses [layout36.py](../images-native/layout36.py). No release ISO.

Both ABIs now accumulate a clipped bounding rectangle. BeginPaint takes that rectangle and restricts the drawing context to it. Only a full paint clears all retained commands. EndPaint verifies that the window owns a paint DC. This subset supports solid brushes, selected system colors and rectangular damage. It does not represent a disjoint region exactly. Partial subtraction, patterned brushes and general background erasure remain incomplete.

[Independent paint tests](paint) compare QMP client pixels before and after each paint. Both architectures changed exactly 11,713 pixels in the rectangle (0,26)–(221,79), then 23,042 at (0,38)–(281,120) in a second session. Probes include wrong-window EndPaint, double close, stale DC, unsupported brush style and full WM_PAINT. The verifier rejected 488 altered paint reports. The [host damage oracle](damage36.py) enumerates clipped pixels in a small grid. All 5,500 comparisons agreed, while the version dropping prior invalidations differed on 208.

Both [original installation helpers](vendor) stop before their entry point at USER32.dll!DrawTextW. Each still lacks 71 of 165 static import bindings. Run frontier.py for this count. Replay archived guest records with each folder’s verify.py. Those executions check recorded observations and do not boot QEMU.

The [geometry regression](regression) passed on both ABIs. The six boots together rejected 912 report changes, six false topologies and eight pixel changes. No storage error 1117 was observed.
