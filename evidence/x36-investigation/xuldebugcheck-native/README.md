# X36.11 — browser BD

Independent QEMU development boot c8cb9bb02dd5e02ecdba7979126ac151. Only OutputDebugStringA in nss3.dll and xul.dll changed since BC. 35 deferred XUL slots remain, 88 across six modules. The original process exits 1 at GetProductInfo. 52 corruptions rejected, no 1117 observed. Replay with python -B qa/verify.py. This isolated diagnostic does not establish a successful installation.
