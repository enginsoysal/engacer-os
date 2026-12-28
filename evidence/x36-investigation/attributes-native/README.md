# X36.11 · File attributes

Source 341beb662afa06993cf5e2439d6498b78c909948, build 8e56e4794cdf6010e28c73bd4347ad0a. No ISO. No observed 1117 in four QEMU boots.

[Caller and disk measurements](metadata/README.md) include cross reads between UTF-8 and wide filenames, 0x26 then 0x80 on disk, intact file contents and negative tests. 76 changed results rejected, including two metadata edits with recalculated hashes. The host test (python -B tests/m14/x36_directory.py) uses simulated paths and deliberately injected errors, including 1117. Eleven mutations detected.

[Original helpers](vendor/README.md) reached 24 GetProcAddress calls, then stopped at RemoveDirectoryA, job code 2, no registration. Another 30 altered records rejected. Replay here with python -B metadata/verify.py and python -B vendor/verify.py.
