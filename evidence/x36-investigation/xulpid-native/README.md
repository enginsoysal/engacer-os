# X36.11 — native thread and named-pipe ownership

Independent QEMU development test on e5786163d23bebf0b160685bf5f0b4c4d1288dab, boot 75de1a9ebce11d655fbf8801034abf00. Serial events confirm distinct processes 10 and 11. Both peers saw server 10. The primary thread identified process 11 before and after its exit and was rejected after close. Challenge and response each matched 128 bytes on disk. 259 mutations rejected. No observed 1117. Only connected named pipes and the tested thread handle kinds are covered. Replay with python -B qa/verify.py.
