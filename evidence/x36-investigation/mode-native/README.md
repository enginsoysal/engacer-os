# X36.11 · CRT file mode variables and accessors

Source ecbe660c8005b28d7cfcc43f78d48303c6f5f65e, development ESP 1fef40b65af398ee93a6ae28551d315b. Four QEMU development boots, no observed 1117. No ISO.

[Guest observations](modes/README.md) compare independent writes, initial values in fresh processes and aliasing on i386 with local Windows reference processes. AMD64 provides direct exports only. The test covers data access. It does not certify stream translation or commit policy. 60 altered reports and two incorrect topologies rejected. The X26 simulated regression rejected 23 mutations.

Both [original helpers](vendor/README.md) reached 102 requests and stopped at msvcrt.dll!__set_app_type. Neither installed. 30 altered records rejected. Replay with python -B modes/verify.py and python -B vendor/verify.py.
