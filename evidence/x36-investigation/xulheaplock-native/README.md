# X36.11 — native heap ownership

Independent QEMU development test on e4bd5a903c406d51a68a3226f4fc93d7db0bb921, boot 69ca91be812810f04942a52ec8a6859a. The same worker could allocate on a separate heap while a recursively locked heap blocked allocation through the first unlock. All six patterns matched. The test included two private heaps, process heap, wrong-owner release and stale handles. 515 mutations rejected. Windows comparison covers valid private heap operations only. No 1117 observed. Replay with python -B qa/verify.py.
