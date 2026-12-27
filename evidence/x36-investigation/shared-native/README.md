# X36 · Shared Windows API logic across two native ABIs

Partial development results. No release ISO, clean installation, Firefox launch or system-wide compatibility claim. QEMU booted cloned disks with each development kernel and matching user runtime. See the independent kits for preparation, measurements, negative controls and limits.

| Production source | Disk build | Evidence |
|---|---|---|
| 01b284dd | 455d84030ee479c6b87b2c70c6f54ef3 | [Shared values, x86 and x64](qemu-values/README.md) |
| 84a1cf78 | 74e957da3ea60cc40464c2a325f3d76c | [File operations and process handles](qemu-paths/README.md) |

## What is shared

The header include/engine/winshared36.h supplies the directory aliases and capacity rules, text-unit counting, version profile, size splitting and signed scaling for both ABIs. The i386 adapter validates guest addresses through the process mappings. The x64 caller uses its own address space. A compatibility version describes the Engacer ABI profile, not an installed copy of Windows.

For each ABI the first fixture tested 256 scaling inputs, twelve string lengths, thirty directory calls, five file-size cases and the version profile. All 304 observations agreed with the independent expectations. Excluding process identity and pointer width, the results matched over 3,424 bytes. All eighteen altered records were detected. The separate host comparison against Windows MulDiv covered 14,913 cases. The synthetic host file-size carry test did not create a multi-gigabyte file.

The second build reuses directory_change36 and the existing V6 file operations behind both ABIs. It supplies i386 CreateDirectoryW, RemoveDirectoryW, DeleteFileW, GetFileAttributesW, SetFileAttributesW, MoveFileW and MoveFileExW (flags 0 and 1). GetCurrentProcess supplies the current-process pseudo-handle consumed by GetExitCodeProcess. This is not a general implementation of process handles. The independent kit includes the observed difference for GetExitCodeProcess(self,NULL). Windows ended the reference process with 0xc0000005. Engacer returned failure with 998 on i386 and 87 on x64. Do not count this as Windows parity.

The second pair agreed on 38 of 39 recorded calls. Each returned six expected 512-byte samples. Both stopped disks contained the correct replacement bytes and hidden attribute 2 on kept.bin. The separately run Windows reference covered three process status cases per architecture. Four of six results agreed, with both null-output cases divergent. Eighteen altered records were detected. No storage error 1117 was observed in the four guest logs.

## Coverage and open work

[All 144 previously unresolved names](coverage.md). Of 117 x64 registration matches, 15 have new i386 bindings in these builds. Four additional directory variants are exercised by the first pair of test programs. The nested setup.exe resolves 36 of 165 static imports, up from 21. The remaining 129 comprise 102 matching x64 names and 27 other imports. A registration is not proof of correct execution. The original MSI helper still fails the mixed writable and executable section check. The host layout tests use the original Firefox and Thunderbird streams. No workaround or interpreter was added.

## Replay

Run python -B qemu-values/verify.py and python -B qemu-paths/verify.py here. No guest will start during replay. At the repository root, use Python 3 and clang/lld-link on Windows. The .shared.log files refer to the first build and .path.log to the second. Use tests/m14/x36_shared.py for the eight adapter mutations, tests/m14/x36_directory.py for the seven directory mutations and tests/m14/muldiv148_host.py for the Windows comparison. The simulated directory operations include injected 1117 failures. This does not constitute a real disk failure. Compile tests/m14/system_directory148_host.c with clang and run the output. Additional logs correspond to x21_host, x25_host, x26_host, x29_host, x36_fixed_native and x36_native_layout in tests/m14. x26_host needs fasmw17335.zip. x36_native_layout needs the Firefox and Thunderbird Binary.WrappedExe files. For the inventory run tests/m14/x36_crt_imports.py --inventory FIREFOX_STREAM NESTED_SETUP using the recorded input hashes.
