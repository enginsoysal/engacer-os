# X36.11 — native registry tree removal

Independent QEMU development boot 4cc8d297b09e37f60212bff03b53a486 on cc5166bc22c10f83a9dabdf90503e38716561dc2. Two boots on the same disposable V6 disk. Checked named subtree deletion, clearing a key while retaining it, read-only refusal and preservation of two control values. All 512 report words matched. 516 mutations rejected, no 1117 observed. Limited to application-owned keys. Removing an entire predefined hive is unsupported. Replay with python -B qa/verify.py.
