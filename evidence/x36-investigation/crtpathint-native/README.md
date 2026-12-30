# X36.11 — native wide paths and unsigned conversion

Independent AMD64 QEMU development boot 939e3aca8a66d36dc2e05cdcab7abf53 on 1b2c466a60f77ecc8b5c14e8eb7512092b4590c8. Run python qa/verify.py. 60 Windows numeric cases including the consumed input and errno, plus 11 path cases. 259 mutations rejected. No 1117 observed. No ISO release.

Run python tests/m14/crtint36.py for the host comparison including 18756 wcstoul cases. Wide paths still use the existing bounded native path representation.
