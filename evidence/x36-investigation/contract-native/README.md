# X36.11 — AMD64 API contracts, first trial (parity rejected)

7e033d1bd39bd6578d10dc01f6b64f8ceef84217. Development ESP SHA256 7addcdcc4d08977f67a74ac972313afb196136f460c0fee18a2c3eec350dc070.
The test exercised 14 statically imported functions using five guest programs. Two intentional terminations and two incorrect imports were detected. No 1117 observed. See qa/README.md and run python -B qa/verify.py.

The 8-byte GetFileVersionInfoW trial differs from Windows. The native implementation returned success after writing only a prefix. Prior host and native tests expected this and therefore missed the discrepancy. Verification here confirms that failure is reproducible. It does not certify parity, generic UCRT support, successful MSI installation or a release.
