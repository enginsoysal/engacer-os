# X36.11 — native shell copy into a directory

Independent QEMU. Source 2f7bc5fde409902466491814d9f6ce5039e64ac3. Development ESP a229cc863071750048f356eba4fa55ef3121f3d4400b9e3db020dfe4921565ee, build 1410646db1648e933596faa8207443c9.

Four boots on x86 and x64. Direct V6 samples and guest readback verify real copies in setup and ordinary app contexts. Each guest checks sixteen shell operation outcomes and three CopyFileW outcomes. The deliberate checksum exit in setup exercises cleanup. The ordinary app leaves the output in Documents. Verify with setup/verify.py and normal/verify.py. 36 altered reports rejected, no observed 1117.

Scope is one regular file and one existing destination directory with silent noninteractive flags. Recursive, wildcard and multi-input shell copies remain unsupported. The vendor import lists are reused static references only. This does not certify application installation or a release.
