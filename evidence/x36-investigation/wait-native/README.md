# X36.11 · Multiple-object waits

Source d82d451316908083221384e704ab5305e2b6e0eb, build 6f255493a8e82f07e762d136311e3a39. Six probe boots plus two original helpers. No observed 1117. No ISO.

[Independent observations](waits/README.md) include all three probe pairs. The first two lacked a usable live scheduler measurement. The observer initially used guest virtual addresses for a physical memory query. After correcting that translation, the third pair showed both main threads waiting on two objects. The guest tests verified consumption order, atomicity, finite timeout, invalid handles, worker wakeup and actual exit status. The profile currently accepts up to 32 handles. The verifier rejected 312 altered observations. X24 simulated host regression passed.

[Original helpers](vendor/README.md) reached 61 lookups and stopped at Sleep. Both returned job code 2 with no registration. Another 30 altered records rejected. Replay here with python -B waits/verify.py and python -B vendor/verify.py.
