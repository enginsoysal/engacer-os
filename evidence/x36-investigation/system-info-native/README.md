# X36.11 · System and native processor information

Source 904f4d0fae4df81e3e5019ba7da87d53603afa2a, build a59d4d666d5ac7320ab82c7b1721feca. Four development boots. No observed 1117. No ISO.

[Independent guest observations](processor/README.md) include CPU traces, CPUID, scheduler masks, both ABI layouts, guard bytes, page protection and real 64 KiB-aligned allocations. The reported address envelope contains holes. The system can execute Windows application code on one scheduler worker. 110 altered measurements rejected.

[Original helpers](vendor/README.md) reached 59 lookups, both stopping at GetFileInformationByHandle, job code 2, no registration. Another 30 altered records rejected. Replay here with python -B processor/verify.py and python -B vendor/verify.py.
