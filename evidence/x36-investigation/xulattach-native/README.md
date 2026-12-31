# X36.11 — native console attachment

Independent AMD64 QEMU development boot d0b2d23c3ec5e658a27072e76fe15bf4 on 5c49083f764cbb8354df081cbb8fa956902ed57b. A detached child joined its parent console, used the console output handle, changed the shared UTF-16 title, and used a separate console before rejoining via PID. Checks include invalid PID, duplicate attach and parent state after child exit. Restricted to live processes in the same job and ownership scope.

Replay with python -B qa/verify.py. 1,027 mutations rejected. No marker for 1117.
