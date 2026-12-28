# X36.11 · File API mode and Unicode paths

Source c21a2c91efae29f28d2b3f42e7740ade5f315fbb, development build 71969b50c4b3c79b2213337f7383c3f8. The previous runs stopped at AreFileApisANSI. This group covers GetACP, GetOEMCP, AreFileApisANSI, SetFileApisToANSI and SetFileApisToOEM, plus file opening through narrow and wide paths.

## Scope of the measurements

[Independent x86 and x64 programs](modes/README.md) switched modes from worker threads, checked that the main thread observed both changes and left the first process in OEM mode. The next process started in ANSI mode. For each architecture, four A/W file operations produced the expected Unicode names and exact bytes on the guest volume. Four malformed paths were rejected with 1113. Both modes use UTF-8 in this desktop profile. Other OEM encodings and simultaneous processes remain untested. The verifier rejected 56 altered records.

[Original MSI trials](vendor/README.md). Firefox and Thunderbird ran in native 32-bit user mode. Each dispatched 11 GetProcAddress calls, up from seven. Both failed at kernel32.dll!GetModuleFileNameW. Job code 2, no registration. Another 30 altered records were rejected. No observed 1117 across the four QEMU boots in this group.

## Replay

Run python -B modes/verify.py and python -B vendor/verify.py here. These verify saved observations. The two linked kits describe the separate guest runs. Development guests used installed disk clones with updated EFI and runtime files. There is no release ISO.

From the repository root run python -B tests/m14/codepage147_host.py and python -B tests/m14/x26_host.py PATH_TO_fasmw17335.zip. See codepage147_host.log and x26_host.log. The host checks include 25,319 codec checks and 23 detected mutations in a simulated environment. A test file encoding error changed the reference euro sign during editing. Restoring the original reference fixed that test without a production change.
