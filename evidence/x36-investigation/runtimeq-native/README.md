# X36.11 — native AMD64 interrupt time and current process modules

6b0083514907b3d291af4fcb0df3819228bd8952 development ESP edf1e4c392632c2f7bc24edde8ea2b716bdce4d91d0d8686972dae73f73c325e.
Run python -B rejected/rejected.py for the failed fixed-address fixture, then python -B qa/verify.py for the relocatable trial.

A fixed-address DLL outside the supported image range still fails. Changing the fixture to allow relocation exercised loading, enumeration and removal. The guest snapshots mapped PE images for the calling process pseudo-handle only. Other process handles remain unsupported. The coarse clock uses scheduler ticks and the precise clock uses the boot HPET and its frequency. No suspend/resume modes tested. No storage error 1117 observed. No ISO or application release.

Reference contracts: [module handles](https://learn.microsoft.com/en-us/windows/win32/api/psapi/nf-psapi-enumprocessmodules), [interrupt time](https://learn.microsoft.com/en-us/windows/win32/api/realtimeapiset/nf-realtimeapiset-queryunbiasedinterrupttime), [precise time](https://learn.microsoft.com/en-us/windows/win32/api/realtimeapiset/nf-realtimeapiset-queryunbiasedinterrupttimeprecise).
