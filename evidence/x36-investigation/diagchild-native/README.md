# X36.11 — setup still exits 2

Diagnostic replay by the developer, not independent acceptance. Source 24ad11201ace68de95e6358c0f078bb67864fe6b, opt-in ENGINE_TRACE_WIN32, installed QEMU disk with trimmed development ESP SHA-256 6018e8debda1ec807fee32d43fc6876cc3095d8432d85f5f501ce77d13fc39a5, build bd3659d0eb4e30f72adb143907957bb9. The pin identifies the earlier base disk, not a new ISO.

The original MSI, staged stream and desktop actions match the prior localui-native experiment. PID 10 reports 346 traced returns, including two directory denials and a later successful directory creation. These events do not establish the reason for the exit. User-mode functions may execute outside that trace. No successful registration. Six new entries remain. No 1117 signature observed. The plugin inventory from the separate isolated experiment does not establish a dependency failure here.

Run python msi/verify.py to replay the negative observation and eight altered-log checks. This is not a new VM boot. The guest harness needs the original MSI, base disk and build environment.
