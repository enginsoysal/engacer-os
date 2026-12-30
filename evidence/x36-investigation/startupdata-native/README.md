# X36.11 — controlled difference on the AMD64 test disk

Source 95f916a600d94415de37db2e0e3d6ef00c705c8a, development ESP 29e5257a5902561b7b96c7852b1084f4. The earlier isolated disk lacked companion data. Adding only the original 55-byte dependentlibs.list changed the outcome from exit 255 to a load of nss3.dll with 24 observed missing WSOCK32 ordinals before the diagnostic cutoff. The causal comparison is limited to this fixture. The original MSI already includes this file.

Run python -B compare/verify.py for the disk comparison, python -B without/verify.py and python -B with-list/verify.py for additional dialog observations. The first message had an empty body. In the second run the external observer reported T02 on capture. Neither run demonstrates browser usability.
