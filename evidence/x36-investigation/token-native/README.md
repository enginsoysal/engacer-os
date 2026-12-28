# X36.11 · Ordinary profile tokens

Development ESP 6e05aa31bcb1a8bf902428de7fea4d70 from 8d4c5fe0bb30e413571bdbf061fb6b8b9261955d. Four repeat QEMU boots on the corrected build. No 1117 observed. No ISO.

[Rejected build](rejected/README.md) d91ab1e4ffafeae08c230b515ed7933e routed x64 tokens into USB dispatch. Both closes failed and later calls still succeeded. Run python -B rejected/acceptance.py to see the rejection and python -B rejected/verify.py to reproduce that defect.

[Profile tests](profile/README.md) confirm successful closes and error 6 on subsequent queries and adjustments. Run python -B profile/compare.py rejected to compare identical guest probe binaries, packages and challenge bytes across builds. Apart from PID the x86 reports stayed identical and seven x64 fields changed per launch. QA rejected 128 altered reports and both false topologies. Host controls caught 26 loader mutations and eight profile mutations. Windows local lookups agreed for 35 privilege identifiers.

Scope is the local interactive user with zero assigned Windows privileges. Queries return the user SID, token type and empty set. A request to enable an unassigned privilege returns TRUE with last error 1300 (ERROR_NOT_ALL_ASSIGNED). No administrator grant, impersonation or assigned-privilege transition is claimed.

[Original setup executables](vendor/README.md) were each requested twice as isolated children. Both stopped before entry at ADVAPI32.dll SetFileSecurityW. QA rejected 32 altered reports and two false topologies. No end-to-end installation. Replay with python -B profile/verify.py and python -B vendor/verify.py.
