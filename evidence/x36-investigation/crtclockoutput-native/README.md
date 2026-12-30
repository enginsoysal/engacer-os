# X36.11 — original installer now reports missing functions in firefox.exe

Development boot f942320a4a0fd946330e4c924c778949 built from b0ff94a4f1db4a52da685a455c5efa374eff0880 with loader diagnostics. The QEMU disk is an expanded 4 GiB test clone. No ISO release. Run python msi/verify.py and python cold/verify.py.

A Files double-click on the unmodified Firefox Setup 160.0.1 MSI reached review, staging and launch. The embedded installer matched its reference bytes. Successive guest disk generations matched 76 unpacked entries and 75 provisional product files by length and SHA-256.

The loader no longer reported the three earlier mozglue.dll imports. PID 11 (default-browser-agent.exe) reached the execution message and exited 0x8000ffff. PID 12 (firefox.exe) exited 1, reporting 18 unresolved imports from firefox.exe without diagnostic cutoff. 92 on-call refusals (75 distinct pairs) are not evidence of calls. The setup helper returned 0 and the overall job failed with the first child status.

The [upstream proxy](https://github.com/mozilla-firefox/firefox/blob/FIREFOX_160_0_1_RELEASE/toolkit/mozapps/defaultagent/proxy/main.cpp#L71-L113) requests a detached process with normal priority. This build rejects that combination in CreateProcessW. No third child was observed. The exact branch behind the agent exit is not proven.

Independent cold boot confirmed no registered product and no intact payload. 94 data files remain (51,344 bytes). Cleanup remains open. No 1117 observed. Sixteen installation controls and fourteen cold-boot controls rejected altered observations.
