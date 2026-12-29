# X36.11 · Native file data permissions from Windows processes

Source 11e7957831b2522539f95fa4e5008027ecdfaf2f. Development ESP 0da65eee47d55aeef4e48259beb4fd68. Six independent QEMU boots on the corrected build. No 1117 observed. No ISO.

[Access](access/README.md) tests both architectures with existing handles, separate processes, a control file and independent V6 inspection. [Write-only](writeonly/README.md) exercises writes at 31 and 4080, with all 4208 bytes checked after restoring access. The earlier [rejected build](rejected/README.md) returned error 8 in both cases. Replay with python -B writeonly/compare.py rejected. The earlier python -B rejected/acceptance.py must fail. Negative controls rejected 724 and 778 altered records respectively.

Supported scope is DACL_SECURITY_INFORMATION for regular files. Both ABIs share one kernel implementation. It translates null, empty and selected Everyone rules to native read and write restrictions. An Everyone deny of 1, 6 or 7 may precede an Everyone GENERIC_ALL allow. Readback encodes the resulting data permissions in canonical self-relative form. There is no general ACL round-trip or per-principal inheritance. Existing memory snapshots are not revoked. Windows path and app checks remain in force. Dirty files reject changes with error 32.

[Child diagnosis](vendor/README.md) reached SHELL32.dll SHGetSpecialFolderLocation on both original setup executables, twice per binary. Neither entered setup. 32 altered reports rejected. Replay each directory with python -B verify.py. Host controls detected 9 descriptor, 6 V6, 8 resize and 26 loader mutations.
