# X36.11 · UTF-8 filesystem operations

Source 69326e835f946069b185db9fbcba9bb0fdd98f26, build ac7f39c4851cc17a1d11ed7e35867c78. Four development boots. No observed 1117. No ISO.

[Independent guest and V6 observations](operations/README.md) include cross-process file contents, movement, replacement, Unicode directories, cleanup, invalid encodings and failing operations. MoveFileExA supports zero flags and replacement only. 174 altered observations rejected. Run python -B tests/m14/x36_directory.py for the simulated path tests. The new and old nonempty checks initially caught the same fault in the opposite order. Both checks are retained. The final run rejected 14 mutations. X26 simulated regression passed.

[Original helpers](vendor/README.md) reached 26 lookups and stopped at GetModuleHandleW. Job code 2, no registration. Another 30 altered records rejected. Replay here with python -B operations/verify.py and python -B vendor/verify.py.
