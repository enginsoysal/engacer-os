# X36.11 — native AMD64 calendar and mathematical functions

Independent development QEMU boots on cd87a492fd34e256e8d626bbcc14141be9fc3f27, ESP SHA-256 39bfa6f4b61a0e285463c74385e878d4876e4b64b1752112898c7f62739ceaa3. No release image. No storage error 1117 observed.

Run python rejected/rejected.py for the failed calendar comparison on fbe23ab5c6d4d74c61c7168fc324418b62678110, then python calendar/verify.py and python gamma/verify.py. Calendar snapshot formatting failed before correction. The same test package passed on retest, with 95 altered results rejected. Scope is the C locale.

All 288 log-gamma probes met the mathematical tolerance, including 33 poles checked for errno. 579 mutations rejected. Windows differed from the mathematical reference in 11 cases near negative integers. This is not a claim of bitwise Windows equivalence. The separate host comparison tests/m14/crtgamma36.py also found 74 double differences and zero float differences against Windows. At -127.99999999999999 Windows gave -464.52808954487693 and the native code gave -464.5207081814601 consistent with the pole limit.

These component tests do not establish original installer success.
