# X36.11 — native math variants and CRT sequences

Development build 4ab854cd3c598dcb10ed0c758ed8be39ccf15d6b, boot a6305f0114459a6511ce8f3132e63c21. Run python -B qa/verify.py. Independent Windows C-locale comparison of 864 results for nine functions plus 256 results for rand after srand, including resets. Maximum observed difference 1 ULP. Exact errno comparisons. 29 mutations rejected. No observed 1117. The CRT sequence is separate from the operating system random source. No claim about simultaneous threads follows from these numbers.
