# X36.11 · English system messages

Source 5da31f5f98d899bc2da3791c5b04cf90400fa8c2, build 44d2ffc09dfada5fb85d2d9a888f0d7f. No ISO. No observed 1117 in four measured boots. One additional Firefox attempt failed during the QMP handshake with no guest serial output. Only its fresh clone repeat provided a measurement.

[FormatMessageA/W trials](messages/README.md) include 96 calls across both architectures. Existing English catalog of 23 system messages shared across x86 and x64. No generic resource or insertion formatting. Allocated output uses LocalFree. The verifier rejected 418 altered probe results.

[Original helpers](vendor/README.md) both reached 22 GetProcAddress requests and stopped at SetFileAttributesA. Job code 2, no registration. Another 30 altered records rejected. Replay the archived checks here with python -B messages/verify.py and python -B vendor/verify.py.
