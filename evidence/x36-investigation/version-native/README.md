# X36.11 · Compatibility version profile

Source 37bea6125d82e1a5b77234c41c26e00526b106a4, build d23b1a62996bc132b28c0d9ead2613d2. Four development boots. No observed 1117. No ISO.

[Independent observations](versions/README.md) compare all bytes of the A/W base and extended layouts, GetVersion, invalid sizes and null requests. The profile 6.1.7601 is a declared compatibility target. It does not assert that Windows is present or every API is implemented. 262 altered observations rejected. The extended tests/m14/x36_shared.py host suite caught 17 mutations including incorrect fields and an overrun.

[Original helpers](vendor/README.md) reached 68 lookups and stopped at CreateEventA. Job code 2, no registration. Another 30 altered records rejected. Replay here with python -B versions/verify.py and python -B vendor/verify.py.
