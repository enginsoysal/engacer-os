# X36.11 — native integer conversion and allocation retries

Independent AMD64 QEMU development boots. No release image. No 1117 observed. The final development build 0f025256cb38e0091ebef7f2036ff11a comes from 83b75e0abc0e90b3d857892e05dde42b85593319.

Run python first/rejected.py for the 18 differing tail bytes on 8ce95a9c9165bccedd9cc9abcaffb694a88cc58f. Run python second/rejected.py for the new single tail difference with a signed value and capacity two on 4803a25123e891851458031c3e24e611b77df6e4. Run python integer/verify.py for the final repeat of the same MSI. All 1136 fields matched, 1139 mutations rejected. Host tests tests/m14/crtint36.py and tests/m14/crtlt36.py compare 37449 parsing cases and 28980 full buffer cases against UCRT.

Run python heap/verify.py for the separate allocation probe. The existing native allocator refuses individual allocations above 24 MiB. This limitation was used to force real failures. It has not been removed. With retries enabled the probe recorded six handler calls from three failures, checked preservation of the old allocation on failed growth and checked a successful smaller zero-filled allocation. 67 mutations rejected. There is no claim of matching Windows memory capacity.
