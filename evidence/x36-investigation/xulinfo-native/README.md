# X36.11 — native file information and resize

Independent AMD64 QEMU boot 9dba4e700a9d7f76d7130713176de51d on 5e142d1a8d7bfe8e955820290394bd6625e3c06d. File length changed from 12,037 to 4,075 and then 16,509 bytes without moving position 8,081. The reopened file and V6 bytes matched the preserved prefix and zero tail. Tested read-only denial, bad lengths and partial filename text. 515 mutations rejected. No observed 1117. Only Standard, Name and AttributeTag queries and EndOfFile updates are implemented by this group. Replay with python -B qa/verify.py.
