# X36.11 — native registry value lookup on AMD64

The first independent test lacked create-subkey access and stopped before the function under test. The corrected test on 9ed09322bb112ed97ac57be7400303e2ef97c32c matched Windows in 19 of 21 cases. The two shorter expanded strings reported 16 bytes instead of 34. Run python -B regget/rejected.py and python -B reggetA2/rejected.py to replay those rejections.

The same corrected MSI on 85156009acfe1b46ad8634d737ce14a21e38b80a, development ESP d9313da48b94b734ac560e16af6b5e1b, matched 21 Windows results. Use python -B qa/verify.py to check the records and 24 mutations. These cases do not exhaust the Windows registry API.

The separate launch observation (python -B isolated/verify.py) used the earlier registry implementation on ESP 607787603d63707c966e89ff2791ac79. It reached RtlRunOnceExecuteOnce, then failed. 35 original PE hashes verified, 40 mutations rejected. No observed 1117. X36 remains open.
