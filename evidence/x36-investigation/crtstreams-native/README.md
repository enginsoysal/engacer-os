# X36.11 — native C locale, file paths and stream operations on AMD64

Three independent development boots in QEMU. No release ISO. Run python -B followed by the corresponding path.

* locale/verify.py — 4c47f50118ab319304920045a076d29e5c21383a. 10 imports. The explicit C locale was compared to 316 host fields including 257 character slots. Unsupported locale labels fail. A worker remained blocked through two timeouts and acquired the lock only after final release.
* paths/verify.py — a57e8ab41187683296e162d0a7b41788c96e90d7. 15 imports. Directory and stream operations, independent lock contention, incompatible sharing, profile denial and 132 verified disk bytes.
* streams/verify.py — 94d8a6c3bfb1c1ecd0a06ae50632d0727947e8c5. 11 imports. A 69,649 byte file read as 16 byte elements returned 4,353 complete elements plus a partial element in the buffer. Also tested binary UTF-16, stream positions and pushback. No test above 4 GiB. Streams remain unbuffered.

All 621 negative report controls rejected. No observed 1117. Test input, run metadata, hashes and limits are in each subdirectory.

inventory/verify.py — static profile of the third build, using the same supplier imports as contractoutput-native/cold. Compared to crtstartup-native, direct MSVCP140.dll imports without a matching name in the runtime image fell from 66 to 36. Eight explicit refusals remained. Name presence does not establish a working import. No product installation claim.
