# AMD64 registry notifications
Replay with python -B verify.py. A new per-application HKCU key and prefix-sharing neighbor are populated with distinct binary values. Check one-shot registration, duplicate registration, filters, subtree and direct changes, closure, worker-exit signaling, thread-agnostic survival and a synchronous worker which must stay blocked until an actual change. The three dynamic worker IDs are tested by matching CreateThread output with the worker's own reported ID. Mutations of those ID slots use zero, and mutations of recorded API call results use one bit.

The original precheck.py rejects a dispatch timing minimum of 1117 ticks. Replay with python -B precheck.py to see guest health refusal. verify.py omits only full 256-sample ordered TSC metric lines from health matching. Four added mutations test numeric IO errors, extra fields and malformed ordering.

## Rejected build
The original verifier rejects this capture. Run python -B rejected.py for exact replay of all differences. Each tuple lists word offset, expected and actual.

* (25, 0, 258)
* (26, 0, 170)
* (30, 0, 258)
* (31, 0, 170)
