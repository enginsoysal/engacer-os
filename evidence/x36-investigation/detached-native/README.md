# X36.11 — native detached child process creation

Independent QEMU development boot d785f3e1e0554dad15da1cd490d70885 on 4e18a96262b4c1cb69019c5337ecb1e9fa8ff8ff. Run python qa/verify.py. No 1117 observed. No ISO release.

The [documented creation flags](https://learn.microsoft.com/en-us/windows/win32/procthread/process-creation-flags) allow a detached process to start without a console and later allocate one. The [upstream proxy](https://github.com/mozilla-firefox/firefox/blob/FIREFOX_160_0_1_RELEASE/toolkit/mozapps/defaultagent/proxy/main.cpp#L71-L113) requests this behavior. An independent synthetic package tested six ordinary, detached and redirected child launches across x86 and AMD64. Both detached children saw three null standard handles. Both redirected children transferred the expected bytes through pipes. AMD64 allocated a console. Combining detached and new-console flags was rejected twice with 50. 251 mutations rejected.

No claim yet that this fixes the original browser agent exit. That requires an original package rerun.
