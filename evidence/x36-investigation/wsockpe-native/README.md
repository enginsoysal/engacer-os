# X36.11 — native legacy sockets

Build 254938c73b653b088acc1767cf24e4c06a613675 first failed the independent probe at ordinal imports 10 and 11. Replay with python rejected/rejected.py. On that same build, a separate diagnostic start of the original browser with its 34 libraries and dependentlibs.list passed the previous legacy socket imports and reported missing CRT imports in nss3. See python isolated/verify.py. This was not an installed browser.

Build 0b5e26c1a04705abee38ca33908d85467b82bec7 added the two IPv4 conversions. Replay python qa/verify.py. The unchanged probe exercised 30 ordinal imports, transferred 128 bytes locally and checked select and half-close. 131 mutations rejected. No observed 1117. Local stream results do not establish remote readiness or half-close support. These are QEMU development disks, not a release ISO.
