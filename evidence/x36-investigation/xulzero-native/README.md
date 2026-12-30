# X36.11 — native binding checkpoint V, browser still fails

Independent run of e223d07a24d6325f74866855caa52ab415570e8b, boot 9d2a871996a5c6888400dd3cb29de056. Across 1793 ordinary XUL imports, zero missing and 120 unavailable on call. The last five changes are three configuration manager and two transaction entries. Across six modules there are 200 unavailable-on-call records. The remaining slots have not been behaviorally certified.

The original process ended with 0xc06d007f after the delayed ADVAPI32 GetSecurityInfo request failed with 127. Five USER32 lookups were also unavailable. See qa/delay.json and run python -B qa/verify.py. 57 mutations rejected, no 1117 seen. The 35 original PE files plus dependentlibs.list used here are an isolated diagnostic, not full installation acceptance.
