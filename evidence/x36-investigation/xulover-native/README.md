# X36.11 — native overlapped connections

QEMU development boot 9e0d36bf69862674e3fc02b5c0dc1dd0. Three pending ConnectNamedPipe requests with explicit events. Wait timed out at 60 ms for 45 ms requested, successful wait 150 ms. Cancellation by request and issuing thread, pending state preserved across a different thread calling CancelIo, 128 bytes transferred. No socket or USB cancellation claim. No 1117 observed. Replay python -B qa/verify.py. 515 mutations rejected.
