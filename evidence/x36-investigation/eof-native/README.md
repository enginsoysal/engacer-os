# X36.11 · End of file

Source 894444158c3956dd8a28b6a3c730c3436244b633, build 773d511bc535afb772013ba9e40cae02. Four development boots. No observed 1117. No ISO.

[Independent V6 and process observations](resize/README.md) cover shrinking, growing, emptying and regrowing a file, retained prefix and cleared tail, stale handles and read-only access. The existing 64 MiB Windows file resize ceiling remains. A size above the ceiling was tested only in tests/m14/x36_end_of_file.py with simulated dirty pages and real resize logic. Seven host mutations and 184 changed guest observations rejected.

[Original helpers](vendor/README.md) reached 54 lookups. Both stopped at GetProcessAffinityMask with job code 2 and no registration. Another 30 altered records rejected. Replay here with python -B resize/verify.py and python -B vendor/verify.py.
