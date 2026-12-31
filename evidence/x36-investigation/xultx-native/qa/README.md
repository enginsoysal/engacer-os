# AMD64 registry transactions
Replay with python -B verify.py. Two new private HKCU keys with independent DWORD and binary values committed together, one rolled back, one abandoned on final transaction handle close. Compare transactional reads and ordinary open results before commit, after commit and again on cold boot. Independent V6 scan tags all four distinct payloads by binary substring.
