# X36.11 · File information by handle

Source 25374711dff7703425fb39f7a3229f921400bbc1, build a2f1add75edb9b0374952b3382852ad7. Four QEMU development boots. No observed 1117. No ISO.

[Independent guest and disk observations](information/README.md) include duplicate and stale handles, 52-byte results, timestamps and actual V6 slots. V6 has no volume serial. The API now returns zero in that field instead of a fixed invented number. A live index is the slot plus one, reusable after deletion. 324 altered measurements rejected.

[Original helpers](vendor/README.md) reached 60 lookups. Both stopped at WaitForMultipleObjects, job code 2, no registration. Another 30 altered records rejected. Thunderbird had two identical CPU entry samples for one guest launch. The initial checker assumed exactly one sample. The revised checker checks each sample and requires one launch and dispatch. Both samples remain available. The reason for duplication is unknown. Replay here with python -B information/verify.py and python -B vendor/verify.py.
