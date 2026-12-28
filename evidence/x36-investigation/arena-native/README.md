# X36.11 · Private i386 allocation extent

Source 7d3f7a15da6abe4e67d3704d8e0b747390e28169, development ESP 3f5d1f8dc7b797a72e31ef13b35446fc. Three QEMU development boots, no observed 1117. No ISO.

[Two processes](arena/README.md) wrote and verified every page of 32 MiB plus 128, 40 MiB and 65 MiB allocations through both malloc and VirtualAlloc. The shared i386 arena is still 128 MiB. Overcommit failed without changing the existing allocation. 88 altered records and one incorrect topology rejected. X22 and X26 rejected 23 and 26 mutations. X22 now exercises the previously unused included FDIV function.

[Original helpers](vendor/README.md) passed the previously rejected allocation. A sample of 15 Firefox files and 17 Thunderbird files matched independent archive extractions. After 84 and 75 successful calls respectively WriteFile failed with error 8. Both installers failed. Residual metadata records (20 and 18), reservations and staging directories remain. Rollback is incomplete. 42 altered records rejected. Replay with python -B arena/verify.py and python -B vendor/verify.py.
