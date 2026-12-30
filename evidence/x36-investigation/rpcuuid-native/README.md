# X36.11 — native RPCRT4 UUID exports

Development build 275fba8640d8365c06456839f84baaf668830a2e, boot a9ea9f81f8e7f9aea57c76400384bcc9. Run python -B qa/verify.py. The independent AMD64 guest probe compared six imported addresses with the in-memory PE export table and dynamic lookups by name and ordinal. 1,774 fields matched, 269 mutations rejected. This covers UUID text operations and ownership of returned strings, not network RPC.

Run python -B isolated/verify.py. In the separate test with 36 original files the only change in XUL refusal slots was the removal of its five RPCRT4 imports. Of 1,793 primary imports, 109 were missing and 120 deferred. Across six modules there were 309 refusals. 49 mutated observations rejected. Exit 1. No observed 1117. Installation and browser execution remain open.
