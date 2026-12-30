# X36.11 — native file buffering and hardware random input

Source 281425d7ba0c5f3c0f3629bdc3689678871ae235, development ESP e6b36b1eaac4be8d66fd6c605be417428ef54ff5d201617be11ef4b14730ff58.

Initial observations halted at marker creation before its content was complete. Both were rejected. Run python -B early/rejected.py and python -B early-nohw/rejected.py. On the repeated runs the disk observer waited for the complete marker, with unchanged MSI and acceptance checks. See each README for sampling details.

Run python -B buffered/verify.py, python -B nohw/verify.py and python -B regression/verify.py. Observed file sizes progress through 1, 14, 16 and 17 bytes. The two CPU configurations exercised both hardware availability and error paths. No assessment of entropy or statistical quality. The existing binary I/O suite also ran again. Five development QEMU boots. No observed 1117. No ISO or product claim.

References: [setvbuf](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/setvbuf) and [rand_s](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/rand-s).
