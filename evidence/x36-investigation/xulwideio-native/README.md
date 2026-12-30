# X36.11 — native handle transfer, buffering and wide output

Initial build 90a7a1557ecbc1712c82cc512ee6b9d7bde83297, boot c216ceb8784b480a3b6decd60b526347. Six checked-format cases disagreed with the reference for short buffers. Replay with python -B rejected/rejected.py. The rejection verifier itself was tightened to check the contents of already divergent buffers on every mutation.

Corrected build 9988beabbc789688c13c61b4a1c0e26e52b216c2, boot 2e2f2b43ce2b002f4c3e8be81cdb4b4a. Identical MSI, 36 format cases, 264 binary output bytes, handle ownership and caller buffer behavior checked in QEMU and on V6. Run python -B qa/verify.py. No remaining differences in this trial. 104 mutations rejected. No marker for 1117. This four-function probe does not rerun the original browser.
