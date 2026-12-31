# X36.11 — native serial communication

Independent AMD64 QEMU diagnostic boot 56ceb8c0abbb2cc87c94e3ef3133cb23 from abfed0b95c3bf9d51a31cda949a83da997c38a31. Same guest image and MSI for three runs. The first receiver confused firmware output with the request. The second captured both payloads but could not establish strict clock ordering and termination. Replay both with python -B rejected-a/rejected.py and python -B rejected-b/rejected.py.

Run python -B qa/verify.py. The independent receiver separated 403 firmware bytes and exchanged one 12-byte request and a distinct 12-byte response via a QEMU ISA UART. The guest set 9600 8N1, rejected invalid baud, exclusive reopen and stale handle. Empty read elapsed 130 ms. 517 mutations rejected. No marker for 1117. Secondary legacy UART only, synchronous IO. No physical hardware, advanced flow control, USB serial or overlapped claim.
