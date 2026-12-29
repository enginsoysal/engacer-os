# X36.11 · Filesystem folder selection

Source 5e6bb32dd7f86ab63a75f8c45cbb24b55885be54, development ESP 9ff6b8843bda7dbafce1a58cf0c4ffec. No ISO. No observed 1117.

[Desktop runs](folders/README.md) exercise 12 dialogs in four guest processes on x86 and x64. Eight choices of Documents or Downloads led to reads of distinct challenge files via the returned PIDLs. Four cancellations returned NULL and 1223 with display buffers unchanged. Unsupported flags and callbacks failed with 50. 392 altered reports and two wrong topologies were rejected. Scope is a filesystem picker. Virtual roots, callbacks and shell image indices are outside the claim.

[Independent child launches](vendor/README.md) stop before entry at ShellExecuteExW twice per original child. Neither browser is installed. Run python -B verify.py in each evidence directory for offline replay.
