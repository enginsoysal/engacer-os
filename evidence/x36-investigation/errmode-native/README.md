# X36.11 · Process error mode

Source 235244ea7eabf8383a341fff01d9810683b718c9, trimmed development ESP c9ec7a9e91a0b0e91ffb66ab3f98d760321e9349deeaf20c77f08ff8049460e2.

[Independent callers](modes) started two parents and four children per ABI. On each architecture processes 10 and 13 began at zero, children 11 and 14 inherited 0x8003 and children 12 and 15 started at zero with CREATE_DEFAULT_ERROR_MODE. Child changes left the parent unchanged. Tests covered previous values, the ignored alignment bit and invalid flags. The checks rejected 252 parent and 128 child report changes. This implements the process setting and inheritance, without claiming Windows error reporting or comprehensive dialog suppression.

[Volume regression](regression) and [original helpers](vendor) run separately. Both children stopped before entry at KERNEL32.dll!SetEnvironmentVariableW on both attempts. Eight of 165 static bindings remain absent per helper. No ISO or complete installation. Run python -B verify.py in each kit.

Six independent QEMU boots. No storage error 1117 observed.
