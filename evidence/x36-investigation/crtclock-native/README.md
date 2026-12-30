# X36.11 — native AMD64 wall clock

Independent QEMU development boot f942320a4a0fd946330e4c924c778949 on b0ff94a4f1db4a52da685a455c5efa374eff0880. Run python qa/verify.py. The time contract routes to the existing native conversion of kernel FILETIME units to Unix seconds. Three measurements of the null-pointer call, return and written value agreed at 1798642041, 1798642042 and 1798642043. Checked against FILETIME and independent host interval. 27 mutations rejected. No 1117 observed. No installation or release claim.
