# X36.11 · Private i386 image header permissions

Source 84a362e8ef481fa06aa15df7a61904c873d32925, development ESP 698ef2f9cc1ae8715b5d81990f003899. Three QEMU development boots, no observed 1117. No ISO.

[Two processes](header/README.md) changed and restored the access on their own copied header pages. The loader keeps the original validated extent. Requests for execution, spanning sections and invalid output fail. 43 changed records and one incorrect topology rejected. The X26 simulated regression rejected 23 mutations.

Both [original helpers](vendor/README.md) changed the 4096-byte header to read-write and back to read-only. Both reached 111 requests. Four names were missing, followed by a failed module load and exception 0xc06d007e. Neither installed. 32 altered records rejected. Replay with python -B header/verify.py and python -B vendor/verify.py.
