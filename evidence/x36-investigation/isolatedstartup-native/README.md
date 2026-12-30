# X36.11 — isolated AMD64 launch rejected twice

See qa/README.md for the two observations on be1e1aec73f883c9dd8fdba522d149fa44807bf2. The runtime logs missing dynamic lookups in user/windows8/api.c (provider_miss1411). Its separate first-use refusal in user/windows8/target-guards145.inc records a return address. The last unsuccessful lookup does not identify that call. The independent call-site analysis points to the statically imported ntdll memset. Neither launch demonstrates a working browser or the original installation.
