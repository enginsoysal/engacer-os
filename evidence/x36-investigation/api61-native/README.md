# X36.11 · Process ABI profiles

Source c53d2125195f0ffe57eba74879f27694027485e5. These are development ESP boots, not ISO acceptance. Profile selection affects version reporting across a distribution. It does not change rights, resolve absent imports or establish general Windows compatibility. The default remains 6.1.7601. Only the version fields of the PEB are tested here, not a fully implemented Windows PEB. Field reference: [NT layouts](https://github.com/winsiderss/systeminformer/blob/master/phnt/include/ntpebteb.h) and [Microsoft ABI caveat](https://learn.microsoft.com/en-us/windows/win32/api/winternl/ns-winternl-peb).

Run tests/m14/x36_versionprofile.py and tests/m14/x36_shared.py with Python from the repository root. See [profile validation](profiles.log) and [shared algorithm controls](profilehost.log). With the native toolchain and tools/build on PYTHONPATH, run python -P -B devprofile61.py or devprofile10.py from the source root using the script path in this directory. Each writes ../dev36/esp.bin. Use separate workspaces or preserve the first ESP before generating the second one.

## Default distribution

ESP cb96a6f97e56bfca5a4e51b904bc2ac0c02b5c63561c5fbfadedb2fa13b1b8a4. [Process observations](profiles), [temporary DLL regression](regression), [setup children](vendor), [import inventory](frontier.log). On each architecture two processes with two threads each report 6.1.7601 via the PEB and version APIs. GetVersion is 0x1db10106. Unknown GetSystemCpuSetInformation remains unavailable (127), incorrect sizes give 87. 812 report mutations per architecture rejected.

Six independent boots on this default ESP. No 1117 observed. All four supplier children return 2. Both first children report 6.1.7601 and receive 1 for PF 10. Thunderbird requests Windows 10 x64, Firefox has an empty message body. These are isolated setup programs, not a full MSI run.

## Opt-in 10.0 distribution

ESP 47490b43c9a86cb04b88156d943356d176477efbc0751a1f21fb994038b8d773. [Layout](layout10.log), [process observations](profiles10), [input comparison](compare.log). From this folder run python compare.py and python profiles10/compare.py profiles. Both profiles have the same source commit, QA installer hashes, compiled programs and input bytes. In each of four reports exactly 24 words change as expected for the version fields and dependent thread result. The unavailable API remains unavailable. The report verifier rejected 812 mutations per ABI.

[Opt-in setup observations](vendor10) and [regression](regression10) covered six independent boots including the primary probes. Both suppliers now query IsWow64Process2 and IsWow64Process and both names and W fallbacks fail with 127. All four child processes still exit 2. Neither profile establishes an install. No 1117 observed in twelve boots.
