# X36.11 — isolated AMD64 browser start, still rejected

Boot c0d6b7dadb89b3b1ad62cf72418188b7 on development build 71093211f58307e04bbf80c48ed9caf3694e6231. The original executable plus 34 PE libraries and dependentlibs.list were placed on the stopped guest disk for a loader test. Run python -B isolated/verify.py. Ten CRT import errors were reported before exit, without the prior diagnostic cutoff. Eighty distinct deferred declarations remain. This is neither an installation nor a working browser. 44 mutations rejected. No observed 1117.
