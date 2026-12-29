# X36.11 · Filesystem folder identifiers

Source 2225624ed97962143268895e36d4fe1f1406e3ee. Development ESP 22dc014b9439ff041dd7ddba4cdc9db0. Four independent QEMU boots. No observed 1117. No ISO.

[Folder probes](folders/README.md) accessed the challenge through the Documents path from SHGetSpecialFolderLocation and SHGetPathFromIDListW, an independent copy after CoTaskMemFree, and SHGetFolderPathW. Four processes on two architectures read the exact bytes twelve times. Each process allocated and released 192 pairs of separate live objects and observed address reuse 191 times. QA rejected 676 altered reports and both false topologies. Host testing covered 259 path lengths and rejected seven mutations.

The item format represents a filesystem path in the current profile. No virtual shell namespace or support for arbitrary foreign PIDLs is claimed. [Separate setup probes](vendor/README.md) stopped twice each at SHFileOperationW before supplier code ran. 32 altered reports and both false topologies were rejected. Replay each directory with python -B verify.py.
