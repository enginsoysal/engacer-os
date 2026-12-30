# X36.11 — independent isolated AMD64 launch after wide output changes

Build 9988beabbc789688c13c61b4a1c0e26e52b216c2, boot 2e2f2b43ce2b002f4c3e8be81cdb4b4a. Process exit 1. Run python -B qa/verify.py. Of 1793 ordinary XUL imports, 22 are missing and 120 unavailable on call. Four slots changed since R, and six modules reported a total of 222 rejection records. See qa/delta.json. All 49 mutations rejected. No marker for 1117.

This diagnostic used 35 original PE files and dependentlibs.list. It does not certify full installation, runtime behavior of all resolved slots, dynamic imports, or browser usability. No ISO was produced.
