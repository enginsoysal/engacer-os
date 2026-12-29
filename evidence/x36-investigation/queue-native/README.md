# X36.11 · Native Windows message queues

Source 13a768679a8956a323411fa74d5046c6d0f930db. Development ESP SHA-256 804b6933bd200847550437c83f2096f8ce5a73f0697db922d6450dbecb4a52a7. The [layout check](layout.log) uses [layout36.py](../images-native/layout36.py). This is an installed development build with no ISO.

The i386 adapter translates 28-byte Windows MSG records to and from the native per-thread queue. Posting records cursor coordinates. Retrieval keeps the last removed queued position per thread. The [independent queue probes](queue) exercise filtered posts, repeated peeks without removal, destructive reads, a second hidden window, quit code, rejected stale handles and dispatch to a real progress window. QMP measures a change from 24 to 76 percent and from 71 to 18 percent in the second process. MSG.pt matched GetMessagePos at (963,652) in all four processes. The probes rejected 368 modified reports and eight modified images.

This does not demonstrate a blocked reader waking on a different thread, general custom window procedures, timer callbacks, all input classes, synthesized paint coordinates or arbitrary cross-process messages. The test drives the supported progress class. Run the separate verify.py scripts to replay archived observations and frontier.py for static inventory. Replay does not boot QEMU.

The [text regression](regression) passed. Both [original installation helpers](vendor) stopped twice at USER32.dll!wsprintfA before executing their entry point. Each lacks 63 of 165 static import bindings. No storage error 1117 was observed in the six boots. No ISO was made.
