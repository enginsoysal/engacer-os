# X36.11 — failed original installer and independent cold boot

Development ESP a229cc863071750048f356eba4fa55ef3121f3d4400b9e3db020dfe4921565ee from 2f7bc5fde409902466491814d9f6ce5039e64ac3, same as ../shellcopy-native. No release ISO. The disposable baseline was enlarged to 4 GiB before boot (msi/volumeqa.py). This allows room for both extracted and copied files. That change on the host does not test the disk installer.

The Files workflow staged the original embedded executable. The last observation per relative path in the provisional destination matches all 75 core entries by size and SHA-256. Several files were initially empty. Sampling spans multiple catalog generations and stops following each file after a content match. These measurements do not establish simultaneous persistence or a functional installation.

Both AMD64 children exited 1. The setup process returned 0 but the job failed with code 1. The 27 distinct unresolved imports are observed diagnostics, not the complete list of incompatibilities. The separate cold boot from the failed guest disk shows no installed product. File metadata and a generation record remain. No 1117 observed in captured traces.

Run python -B msi/verify.py and python -B cold/verify.py to replay the checks and negative controls. Original binaries and VM disks excluded.
