# X36.11 — native global memory resize

Development build 2182dbcdd96bca4e2334c572b4481f532f0fc82f, boot 29dbf45e447f9f736b8f1856d366e070. Independent QEMU test moved fixed and movable blocks, checked discard and restoration and repeated three extra grow/shrink cycles per block. 512 bytes survived a rejected allocation and 1,024 control bytes matched. 1,027 mutations rejected. No observed 1117. Only normal resize operations compared with Windows. Existing process heap limits still apply. Replay with python -B qa/verify.py.
