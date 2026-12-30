# X36.11 — native UTC profile queries

Independent QEMU development boot 851656643a3ab97d8d92d6938e6efb69 on c1f826a719a3a34b4c4ea30f1372111c8acfa517. Four clock and 14 annual time zone cases, including guest clock consistency and refusal of missing zone keys. 515 mutations rejected, no 1117 observed. The installed native profile is UTC only. No daylight transition database. Replay with python -B qa/verify.py.
