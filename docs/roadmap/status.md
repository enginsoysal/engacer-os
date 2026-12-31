# Current status

**[Engacer OS X35 · Installation generations and stale handles](https://github.com/enginsoysal/engacer-os/releases/tag/x35-installer-preview)** · [ISO](https://github.com/enginsoysal/engacer-os/releases/download/x35-installer-preview/EngacerOS-M14LOCAL.iso) · [USB image](https://github.com/enginsoysal/engacer-os/releases/download/x35-installer-preview/EngacerOS-M14LOCAL-usb.img) · [SHA-256](https://github.com/enginsoysal/engacer-os/releases/download/x35-installer-preview/SHA256SUMS.txt)

Use a disposable VM. X35 checks the stored installation generation before admitting a replacement and tests access after a same-path reinstall. Firefox and Thunderbird still cannot install. Physical USB boot remains unverified.

[Report and limits](x35.md) · [B01–B06 and X01–X45 roadmap](independent-os-x64.md) · [Exact build source](https://github.com/enginsoysal/engacer-os/tree/5b70f45a0159e3f1208f789cf75afa96d77a4ddf) · [Test evidence](https://github.com/enginsoysal/engacer-os/tree/x35-installer-preview/evidence/x35)

## X36 in progress · Firefox installation is blocked

**X36.11 · Native API development.** All 22 previously missing XUL imports now bind. 88 of 120 initially deferred XUL calls now bind in development tests. 32 remain unavailable, with 85 deferred slots across six modules. Isolated startup still exits 1 at GetProductInfo. No successful Firefox installation or X36 ISO yet. X35 remains the public download.

Each row links to tested development code. The string-copy report includes a repeat with improved logging for decorated names. Independent QEMU runs used installed disk clones with updated boot and runtime files. Rows marked n/a cover separate OS checks or isolated setup.exe launches without repeating MSI extraction. The lookup count includes unsuccessful requests. Some rows show a later failure after the lookups have completed. It measures how far each original helper got during startup. It is not a completion percentage or a count of working functions. No storage error 1117 was observed in the reported runs. A failed QMP connection with no guest output was repeated on a fresh clone.

| Independent measurements | Lookups per helper | Observed issue |
| --- | ---: | --- |
| [Critical sections](https://github.com/enginsoysal/engacer-os/tree/6af19689fbd4563058a747e88e8ed7232dadabbf/evidence/x36-investigation/critical-native) | 7 | AreFileApisANSI |
| [Unicode paths](https://github.com/enginsoysal/engacer-os/tree/b4aef5107884570d4ac4e3fff682e2b7f0e3018e/evidence/x36-investigation/file-api-native) | 11 | GetModuleFileNameW |
| [Executable and DLL paths](https://github.com/enginsoysal/engacer-os/tree/5b2821c057419577a3ed1133d1d7bebe6e1aa2c1/evidence/x36-investigation/module-native) | 13 | LocalFree |
| [Fixed local memory](https://github.com/enginsoysal/engacer-os/tree/d5b99f4a4c081008d61d3c97a5bb53eae250934f/evidence/x36-investigation/local-native) | 14 | FormatMessageW |
| [English system messages](https://github.com/enginsoysal/engacer-os/tree/e2b4da9f883f38220f9484a42905b3795d1bde75/evidence/x36-investigation/message-native) | 22 | SetFileAttributesA |
| [File attributes](https://github.com/enginsoysal/engacer-os/tree/7014d29b7d8ddd2a2c6f3f552bf3dbbc53b68748/evidence/x36-investigation/attributes-native) | 24 | RemoveDirectoryA |
| [Directory and file operations](https://github.com/enginsoysal/engacer-os/tree/4aa0635ab8d2e3d667b58113acdbd2c234bcb3e9/evidence/x36-investigation/directory-native) | 26 | GetModuleHandleW |
| [Module handles](https://github.com/enginsoysal/engacer-os/tree/4f3d7b6f259fedf255b0db6d0883ee3ddd992c10/evidence/x36-investigation/module-handles-native) | 31 | SetCurrentDirectoryW |
| [Working directory](https://github.com/enginsoysal/engacer-os/tree/ef66befc69074659d9b4af493d42b65b31afc5fd/evidence/x36-investigation/cwd-native) | 36 | GetTempPathA |
| [Temporary files](https://github.com/enginsoysal/engacer-os/tree/123b9110f0d8d94daac26a00df3c084373306aa8/evidence/x36-investigation/temp-native) | 40 | FindClose |
| [File searches](https://github.com/enginsoysal/engacer-os/tree/36f224c3a4261dc272ba43c8608ae26b945e20a7/evidence/x36-investigation/find-native) | 53 | SetEndOfFile |
| [File length](https://github.com/enginsoysal/engacer-os/tree/8897d9d7f7fa8250d28c9f14877406fe2e12f17f/evidence/x36-investigation/eof-native) | 54 | GetProcessAffinityMask |
| [Process affinity](https://github.com/enginsoysal/engacer-os/tree/0bb3cf1443c262274d559d2307327d5ddfac9564/evidence/x36-investigation/affinity-native) | 56 | GetSystemInfo |
| [Processor information](https://github.com/enginsoysal/engacer-os/tree/f0032104451ddb9982ff909da4e6855b9ad4d635/evidence/x36-investigation/system-info-native) | 59 | GetFileInformationByHandle |
| [File information by handle](https://github.com/enginsoysal/engacer-os/tree/f93ed481453d8042b189b43f8a60f1d479032f9d/evidence/x36-investigation/file-info-native) | 60 | WaitForMultipleObjects |
| [Multiple-object waits](https://github.com/enginsoysal/engacer-os/tree/be668f55f73c3bd1b393a5ff01b156197fe267ef/evidence/x36-investigation/wait-native) | 61 | Sleep |
| [Thread sleep and yielding](https://github.com/enginsoysal/engacer-os/tree/d5ae27a40f97d20e4322eff25c7b00c8328e8cfe/evidence/x36-investigation/sleep-native) | 64 | GetVersionExA |
| [Compatibility version](https://github.com/enginsoysal/engacer-os/tree/1cbefa7991f47b75611e3a903befa630b6b7e3b1/evidence/x36-investigation/version-native) | 68 | CreateEventA |
| [Named and anonymous events](https://github.com/enginsoysal/engacer-os/tree/6b652f8fed84ec459539968c07edb3d40122efb0/evidence/x36-investigation/events-native) | 70 | CreateProcessA |
| [Process creation and waits](https://github.com/enginsoysal/engacer-os/tree/bc0b1cf09e79727ab9946cd144fc6dda63d2a07f/evidence/x36-investigation/spawn-native) | 72 | MapViewOfFile |
| [Shared memory views](https://github.com/enginsoysal/engacer-os/tree/bde71031bd7b546d546e19ff090e488d174b113c/evidence/x36-investigation/map-native) | 74 | RaiseException |
| [Software exceptions](https://github.com/enginsoysal/engacer-os/tree/38c28ec32879da8d77f90dee29d3de6c27c40027/evidence/x36-investigation/raise-native) | 75 | InterlockedExchange |
| [Atomic LONG operations](https://github.com/enginsoysal/engacer-os/tree/7ae8fc08dd2a4a3e2ea39bfe11ac0413cdb16bb3/evidence/x36-investigation/atomic-native) | 77 | GetStartupInfoA |
| [Startup information](https://github.com/enginsoysal/engacer-os/tree/963932dcd20101f167427c8ac8539a7eec34c25a/evidence/x36-investigation/start-native) | 78 | msvcrt.dll!memcpy |
| [CRT byte operations](https://github.com/enginsoysal/engacer-os/tree/608e4f6eba1afa0ecd116f45c3b8bf20f121fe7c/evidence/x36-investigation/bytes-native) | 79 | msvcrt.dll!_CxxThrowException |
| [C++ throw delivery](https://github.com/enginsoysal/engacer-os/tree/38d58e846793a2a533f99b79aa57d6e4e46405af/evidence/x36-investigation/throw-native) | 81 | msvcrt.dll!strstr |
| [CRT byte strings](https://github.com/enginsoysal/engacer-os/tree/674cdc4c0d206e41d83d456c36bb0cb102b68263/evidence/x36-investigation/strings-native) | 82 | msvcrt.dll!wcsstr |
| [CRT UTF-16 strings](https://github.com/enginsoysal/engacer-os/tree/ff9361faf13f44b75ad44f1c32d2437ae660d940/evidence/x36-investigation/wide-native) | 86 | msvcrt.dll!_beginthreadex |
| [CRT thread lifetime](https://github.com/enginsoysal/engacer-os/tree/8eff50834b050a262458c6b820fba06c10039509/evidence/x36-investigation/crtthread-native) | 87 | msvcrt.dll!_except_handler3 |
| [i386 SEH3 scope dispatch](https://github.com/enginsoysal/engacer-os/tree/6cf8d2050ee4795d4f3cd532d82e9b45164f8854/evidence/x36-investigation/seh-native) | 88 | msvcrt.dll!wcsncpy |
| [CRT string copies and diagnostic repeat](https://github.com/enginsoysal/engacer-os/tree/79736eb7c5511e394daedf2d986e4f640f85a38b/evidence/x36-investigation/copystr-native) | 90 | msvcrt.dll!?terminate@@YAXXZ |
| [Default CRT process termination](https://github.com/enginsoysal/engacer-os/tree/66bae6db61c4a9194c32ceabe5af3b90e3950a9f/evidence/x36-investigation/term-native) | 91 | msvcrt.dll!??1type_info@@UAE@XZ |
| [Type information cache lifetime](https://github.com/enginsoysal/engacer-os/tree/0c8bc624dc834b00328ae8af9f5f6b9c344cf148/evidence/x36-investigation/rtti-native) | 93 | msvcrt.dll!_XcptFilter |
| [CRT hardware exception signals](https://github.com/enginsoysal/engacer-os/tree/97d3d3319a5a1676151c2e60338e8351f1c93b8f/evidence/x36-investigation/sig-native) | 94 | msvcrt.dll!exit |
| [CRT exit callbacks](https://github.com/enginsoysal/engacer-os/tree/7a1b93033b6f6804c7a3319b7ac8619c22805d9e/evidence/x36-investigation/exit-native) | 95 | msvcrt.dll!_acmdln |
| [Command-line data exports](https://github.com/enginsoysal/engacer-os/tree/fd3338aea04ccadc509abae331b0b12cd43c0b33/evidence/x36-investigation/command-native) | 96 | msvcrt.dll!__getmainargs |
| [Startup arguments and environment](https://github.com/enginsoysal/engacer-os/tree/d90db1a2acfacdc47143e2fe5d2d2259e90d4026/evidence/x36-investigation/args-native) | 97 | msvcrt.dll!_initterm |
| [Initializer tables](https://github.com/enginsoysal/engacer-os/tree/772b433a05c73b2811b8702448bad5b22f6ef0df/evidence/x36-investigation/init-native) | 98 | msvcrt.dll!__setusermatherr |
| [Math error callbacks](https://github.com/enginsoysal/engacer-os/tree/78134776782dc5ee8cac2af6f2313a72ff2f38e9/evidence/x36-investigation/math-native) | 99 | msvcrt.dll!_adjust_fdiv |
| [i386 FDIV data and loader stack repeat](https://github.com/enginsoysal/engacer-os/tree/400523ae4b8126a2087f7970d8b23ea7965bac7e/evidence/x36-investigation/fdiv-native) | 100 | msvcrt.dll!__p__commode |
| [CRT mode data and accessors](https://github.com/enginsoysal/engacer-os/tree/06f1d54505a319b7704673de7c323ceeedbc6ac2/evidence/x36-investigation/mode-native) | 102 | msvcrt.dll!__set_app_type |
| [CRT diagnostics and modal interaction](https://github.com/enginsoysal/engacer-os/tree/f876cbaabe0fda06be9909f0e83014656ca1b580/evidence/x36-investigation/atype-native) | 103 | msvcrt.dll!_controlfp |
| [Floating-point control](https://github.com/enginsoysal/engacer-os/tree/c288536e2d82a4a8c566e690bce4657a69797826/evidence/x36-investigation/control-native) | 105 | msvcrt.dll!_EH_prolog |
| [i386 exception frame setup](https://github.com/enginsoysal/engacer-os/tree/1b31ec1d4182aebee065ccb5226cd107ad4dea35/evidence/x36-investigation/prolog-native) | 106 | msvcrt.dll!__CxxFrameHandler |
| [C++ EH3 catch dispatch and cleanup](https://github.com/enginsoysal/engacer-os/tree/f02b0bfeab24e080759556cfd8818ec15eab9c62/evidence/x36-investigation/cpp-native) | 107 | msvcrt.dll!_purecall |
| [Pure virtual dispatch](https://github.com/enginsoysal/engacer-os/tree/6d9c86fb6f494a682d748dd08dc978ae91124658/evidence/x36-investigation/pure-native) | 107 | Page fault at 0x40020f after VirtualProtect |
| [PE32 header permissions](https://github.com/enginsoysal/engacer-os/tree/59c62953653b97e8a5890cdbe10a8f6eada91508/evidence/x36-investigation/header-native) | 111 | FindFirstStreamW plus three other missing exports |
| [Default file stream enumeration](https://github.com/enginsoysal/engacer-os/tree/d13990b268d265e133339c456bf2d7297b23499c/evidence/x36-investigation/stream-native) | 111 | SetDefaultDllDirectories and SetDllDirectoryW |
| [Private DLL search directories](https://github.com/enginsoysal/engacer-os/tree/5897a8d59fef9e62f14886cd4bf5f29ca1ff2acb/evidence/x36-investigation/dll-search-native) | 112 | GlobalMemoryStatusEx then OLEAUT32.dll |
| [Extended memory status](https://github.com/enginsoysal/engacer-os/tree/2ac0b3a339605a079782475ca922ad8e31b4f5c4/evidence/x36-investigation/memory-ex-native) | 112 | OLEAUT32.dll load failed |
| [Automation strings](https://github.com/enginsoysal/engacer-os/tree/f3bdb121cf1fadd0000c3d5bab48ae0484fa2dc0/evidence/x36-investigation/bstr-native) | 115 | OLEAUT32 ordinal 9 (VariantClear) |
| [Automation value ownership](https://github.com/enginsoysal/engacer-os/tree/50946435817524448abc193f82835598c1651510/evidence/x36-investigation/variant-native) | 115 | USER32.dll after FormatMessageW |
| [Heap and directory diagnostics](https://github.com/enginsoysal/engacer-os/tree/b0ded8b4e840180090a65b724c6c5354cdccd560/evidence/x36-investigation/io-measurements) | 115 | 32 MiB allocation ceiling |
| [Large i386 allocations and extracted file checks](https://github.com/enginsoysal/engacer-os/tree/ef26b29fb5ab1e0d04fc87f77238006a52647a6e/evidence/x36-investigation/arena-native) | 115 | WriteFile error 8 |
| [Buffered file writes](https://github.com/enginsoysal/engacer-os/tree/ba0b8abda99da7afb91abe9aade76e0ddd0f0fc9/evidence/x36-investigation/dirty-native) | 115 | Firefox extent and Thunderbird RegEnumKeyW |
| [Growing-file checkpoints and both full DLLs](https://github.com/enginsoysal/engacer-os/tree/99c390a4463aa20b3352139fd3a2a890f4333681/evidence/x36-investigation/extent-native) | 115 | Both children require RegEnumKeyW |
| [Child registry enumeration and deletion](https://github.com/enginsoysal/engacer-os/tree/125bf7ad0ebe50d45e6a2a4d55846078fde32c83/evidence/x36-investigation/regchild-native) | n/a | AdjustTokenPrivileges |
| [Profile token lifetime and unassigned privileges](https://github.com/enginsoysal/engacer-os/tree/32f931759507cf41e4d3aa390864ad035fe2e044/evidence/x36-investigation/token-native) | n/a | SetFileSecurityW |
| [Native V6 permissions and Text Editor](https://github.com/enginsoysal/engacer-os/tree/e2ef716d4441763dbe65427fa06a9475ad99481b/evidence/x36-investigation/volume-rights) | n/a | Three cold boots, including restoration |
| [Windows file data restrictions](https://github.com/enginsoysal/engacer-os/tree/9b57968ce1de2996099c7c61a86e5acdfbaa437a/evidence/x36-investigation/dacl-native) | n/a | SHGetSpecialFolderLocation |
| [Filesystem folder identifiers](https://github.com/enginsoysal/engacer-os/tree/fe1cd34193fc6f2f986c62672ac31029b43d5b05/evidence/x36-investigation/pidl-native) | n/a | SHFileOperationW |
| [Silent file deletion](https://github.com/enginsoysal/engacer-os/tree/94c12fd5b1ac6803393c544eb6bc36293e65b9b8/evidence/x36-investigation/fileop-native) | n/a | SHBrowseForFolderW |
| [Native folder selection](https://github.com/enginsoysal/engacer-os/tree/c77b5e6a4575b26cea2064b731a892ba696b4f46/evidence/x36-investigation/browse-native) | n/a | ShellExecuteExW |
| [Native executable launches and preserved timeout](https://github.com/enginsoysal/engacer-os/tree/6a286a8eb0c443bef8e6835d790423eff52b8fe7/evidence/x36-investigation/execute-native) | n/a | SHGetFileInfoW |
| [Filesystem labels](https://github.com/enginsoysal/engacer-os/tree/f2d9f81829a297f7d8255323a59b2fc5bb535b4a/evidence/x36-investigation/fileinfo-native) | n/a | OleInitialize |
| [Thread apartment lifetime](https://github.com/enginsoysal/engacer-os/tree/9219ee635356bd375a872290c9a5c9bc9bd087e1/evidence/x36-investigation/ole-native) | n/a | CoCreateInstance |
| [In-process ShellLink activation](https://github.com/enginsoysal/engacer-os/tree/bb27589a59b5aae5ca3897cf110f3aedc40bd75b/evidence/x36-investigation/activation-native) | n/a | IIDFromString |
| [Interface identifier conversions](https://github.com/enginsoysal/engacer-os/tree/ebc92bc9a4f73f47f8830b4ceb10b0e0bfd1d5b2/evidence/x36-investigation/iid-native) | n/a | COMCTL32 ordinal 17 |
| [User-mode progress controls and rejected builds](https://github.com/enginsoysal/engacer-os/tree/62dee26a7cf48fdb54153d06b66c54d8d43df37a/evidence/x36-investigation/controls-native) | n/a | COMCTL32.dll!ImageList_Create |
| [Masked image lists and progress regressions](https://github.com/enginsoysal/engacer-os/tree/4095b9d18b1f2cf2256e402bd1a55ff591f8e594/evidence/x36-investigation/images-native) | n/a | USER32.dll!GetClientRect |
| [Client bounds, coordinates, state and titles](https://github.com/enginsoysal/engacer-os/tree/04be77b219203e7fcd2adeec1cca344130401dd3/evidence/x36-investigation/geometry-native) | n/a | USER32.dll!EndPaint |
| [Partial painting and DC ownership](https://github.com/enginsoysal/engacer-os/tree/604dface2e14ec66b72f3c85626d580e69f9c111/evidence/x36-investigation/paint-native) | n/a | USER32.dll!DrawTextW |
| [Single-line text layout and output](https://github.com/enginsoysal/engacer-os/tree/1472f72f6d000fe7316a3872fbef0539e8518b18/evidence/x36-investigation/drawtext-native) | n/a | USER32.dll!DispatchMessageW |
| [Message queues and dispatch](https://github.com/enginsoysal/engacer-os/tree/1dc03f33b197c0943adde2939f95af32cef28580/evidence/x36-investigation/queue-native) | n/a | USER32.dll!wsprintfA |
| [Formatting and character navigation](https://github.com/enginsoysal/engacer-os/tree/b19e4495bb0d306cafbf2e77c40a6164b5b88630/evidence/x36-investigation/userformat-native) | n/a | USER32.dll!MessageBoxIndirectW |
| [Modal window choices](https://github.com/enginsoysal/engacer-os/tree/ef3c08ccde31079470052d3ce454d5f24b5cb8f4/evidence/x36-investigation/msgbox-native) | n/a | USER32.dll!GetDlgItemTextW |
| [Child IDs, labels and checkboxes](https://github.com/enginsoysal/engacer-os/tree/94a9e09e464ab137688a5c507a367c13399b3f66/evidence/x36-investigation/children-native) | n/a | USER32.dll!GetSystemMetrics |
| [Display and usable desktop](https://github.com/enginsoysal/engacer-os/tree/2fd21585d8f407b39c03bc136c329c7c32c2cb51/evidence/x36-investigation/metrics-native) | n/a | USER32.dll!AppendMenuW |
| [Menu tree lifecycle](https://github.com/enginsoysal/engacer-os/tree/2354b8d3d1596cb4c641b6400efeaadf77d5b2f2/evidence/x36-investigation/menutree-native) | n/a | USER32.dll!TrackPopupMenu |
| [Popup menu input](https://github.com/enginsoysal/engacer-os/tree/406413a32f305e007c39128a7e677bf96b45f947/evidence/x36-investigation/popup-native) | n/a | USER32.dll!OpenClipboard |
| [Global memory objects](https://github.com/enginsoysal/engacer-os/tree/154cf6b4bc60252eca01f7e47fab80210970d503/evidence/x36-investigation/globalmem-native) | n/a | USER32.dll!OpenClipboard |
| [Desktop clipboard transfer](https://github.com/enginsoysal/engacer-os/tree/defaaa5c27fce1654a25bbc8ae345cc0c2d2f058/evidence/x36-investigation/clip-native) | n/a | USER32.dll!CallWindowProcW |
| [Restoring native window procedures](https://github.com/enginsoysal/engacer-os/tree/8650ac34d0cc64754e6189f5dc1868154f09e1af/evidence/x36-investigation/proc-native) | n/a | USER32.dll!LoadCursorW |
| [Visible system cursors](https://github.com/enginsoysal/engacer-os/tree/efcd1c2207946cfa6b8b0385fa88e291aa132d4f/evidence/x36-investigation/cursor-native) | n/a | USER32.dll!SetWindowPos |
| [Placement, resizing and visibility](https://github.com/enginsoysal/engacer-os/tree/464540595caa881b13b649cb2bf7214bbf3b53ef/evidence/x36-investigation/pos-native) | n/a | USER32.dll!SetClassLongW |
| [Native application window classes](https://github.com/enginsoysal/engacer-os/tree/3adae1433ab0ea4fda37bc8634c890193ee4ef02/evidence/x36-investigation/class-native) | n/a | USER32.dll!GetSystemMenu |
| [Per-window system menus](https://github.com/enginsoysal/engacer-os/tree/f679a87eb90594d5728df386c58c90ca5b15b999/evidence/x36-investigation/sysmenu-native) | n/a | USER32.dll!EndDialog |
| [Resource dialogs and foreground](https://github.com/enginsoysal/engacer-os/tree/a9738a3adef01a0409325c3903c39f93d41c52da/evidence/x36-investigation/dialogres-native) | n/a | USER32.dll!ExitWindowsEx |
| [GUI timers and session policy](https://github.com/enginsoysal/engacer-os/tree/fb1844c4f59a0c762ccc71d5879a27b97e58afa5/evidence/x36-investigation/timers-native) | n/a | USER32.dll!SendMessageTimeoutW |
| [Window lookup and dispatch](https://github.com/enginsoysal/engacer-os/tree/73ff4a76a495b615896268c601393da42d0eda32/evidence/x36-investigation/route-native) | n/a | USER32.dll!LoadImageW |
| [Bitmap and icon loading](https://github.com/enginsoysal/engacer-os/tree/d47149df9a82a3ca019243ead66a1cdb6b66b337/evidence/x36-investigation/loadimage-native) | n/a | GDI32.dll!CreateFontIndirectW |
| [Font selection and rendering](https://github.com/enginsoysal/engacer-os/tree/f8a55d1435e952a08b8de6c89466b44bcfba9ec7/evidence/x36-investigation/fonts-native) | n/a | KERNEL32.dll!lstrcpyA |
| [String operations](https://github.com/enginsoysal/engacer-os/tree/d7c0c6f30a840e1c3bb7ae3f441b38b057a6d4be/evidence/x36-investigation/lstrings-native) | n/a | KERNEL32.dll!GetTempFileNameW |
| [Temporary files and paths](https://github.com/enginsoysal/engacer-os/tree/a2ea44fa484ce5721964ac083754720715822aa6/evidence/x36-investigation/tempname-native) | n/a | KERNEL32.dll!GetDiskFreeSpaceW |
| [Disk occupancy and cleanup](https://github.com/enginsoysal/engacer-os/tree/da7569468e70eb94be50c2764d12ffa6b76eb417/evidence/x36-investigation/space-native) | n/a | KERNEL32.dll!SetErrorMode |
| [Process error mode](https://github.com/enginsoysal/engacer-os/tree/58cd941c3caebb99c99428dfd5d718aa87827f60/evidence/x36-investigation/errmode-native) | n/a | KERNEL32.dll!SetEnvironmentVariableW |
| [Process environment](https://github.com/enginsoysal/engacer-os/tree/1c19be1959022e1bb0695aa8b403a3c435cbdc2d/evidence/x36-investigation/envvars-native) | n/a | KERNEL32.dll!CopyFileW |
| [CopyFileW on V6](https://github.com/enginsoysal/engacer-os/tree/ccbc3bf17e2b1ba1715ec9699e6076106d9b84e5/evidence/x36-investigation/copyfile-native) | n/a | KERNEL32.dll!GetShortPathNameW |
| [File names and search order](https://github.com/enginsoysal/engacer-os/tree/24d466a1ef7777e1278c8b3d083a83f3c71d7776/evidence/x36-investigation/pathlookup-native) | n/a | KERNEL32.dll!LoadLibraryExW |
| [LoadLibraryExW](https://github.com/enginsoysal/engacer-os/tree/64a39fd785d094ae769954929806c6e515a5315e/evidence/x36-investigation/loadex-native) | n/a | KERNEL32.dll!WritePrivateProfileStringW |
| [INI and original PE32 entry](https://github.com/enginsoysal/engacer-os/tree/343ec6914e81542eded941e9b4ef9bd2548c41a6/evidence/x36-investigation/profiles-native) | n/a | Child exit 2 after entry |
| [Language and account groups](https://github.com/enginsoysal/engacer-os/tree/63eab98c29554d87c9a88716d667581ed980b91f/evidence/x36-investigation/uiprof-native) | n/a | Plug-in directory error |
| [Existing profile directories](https://github.com/enginsoysal/engacer-os/tree/5f5ae32b1ce3356918f148a2d0053cc18afb6fbd/evidence/x36-investigation/ancestors-native) | n/a | DLL mapped, child exit 2 |
| [Class IDs and private DLL handles](https://github.com/enginsoysal/engacer-os/tree/9de142cd795bea8a86f27291bbe5685d13c7e342/evidence/x36-investigation/guidtext-native) | n/a | Processor query missing, child exit 2 |
| [CPU feature detection](https://github.com/enginsoysal/engacer-os/tree/fe1707a4245e729737c97426e5c1f87fd66b6468/evidence/x36-investigation/cpufeatures-native) | n/a | Two CPU models, child exit 2 |
| [Private temporary DLL reuse](https://github.com/enginsoysal/engacer-os/tree/2ed6155ce33341d89ca464850349a91a7947b262/evidence/x36-investigation/modtemp-native) | n/a | Absolute lookup restored, child exit 2 |
| [Two guest ABI profiles](https://github.com/enginsoysal/engacer-os/tree/a5ea5d21115d5bd86e68d77d62d5ca8bf64e0a56/evidence/x36-investigation/api61-native) | n/a | Architecture queries missing, child exit 2 |
| [Architecture of referenced processes](https://github.com/enginsoysal/engacer-os/tree/c8806ded6ada275e2b70783dde94e92bb30be992/evidence/x36-investigation/machine-native) | n/a | Two setup timeouts, DLL error 127 |
| [Copying process and pipe handles](https://github.com/enginsoysal/engacer-os/tree/dc1f6f771a4b3a3c3325973cb9095d89028a89d7/evidence/x36-investigation/dup36-native) | n/a | Supplier observer timed out |
| [INI values and setup crashes](https://github.com/enginsoysal/engacer-os/tree/9cceca9fc5f69210abd71f4894cf54597bda6eb4/evidence/x36-investigation/iniint-native) | n/a | Child failures despite wrapper success |
| [Strings in executables and DLLs](https://github.com/enginsoysal/engacer-os/tree/77d338915f36272ed4ed3623ed57b53400da9ac2/evidence/x36-investigation/loadstr-native) | n/a | 14 plug-in imports unresolved |
| [Window classes and creating threads](https://github.com/enginsoysal/engacer-os/tree/beb27bcd8e31e0e75b2d3ccf6686707a69f585a4/evidence/x36-investigation/winid-native) | n/a | 12 plug-in imports unresolved |
| [Dynamic global memory](https://github.com/enginsoysal/engacer-os/tree/9e72f4d30ea50cfa599c0dfb5bf8fc9fe01ca16e/evidence/x36-investigation/globalgrow-native) | n/a | 300 live blocks per process, both setup children failed |
| [PE32 loader errors](https://github.com/enginsoysal/engacer-os/tree/57241a36cf544a77f7bee45551952fe7fe2d0010/evidence/x36-investigation/binderr-native) | n/a | Two independent processes and four observed plug-in failures |
| [Active popup and owner](https://github.com/enginsoysal/engacer-os/tree/ab8219526ca4e40711a235231c3d468c8d92bca2/evidence/x36-investigation/popupowner-native) | n/a | Four processes retested with desktop focus and pixel evidence |
| [Keyboard message translation](https://github.com/enginsoysal/engacer-os/tree/c4b6593d2dd3de3a86b1098ce21d83168306ee2e/evidence/x36-investigation/translate-native) | n/a | Native key input, stale windows and both architectures retested |
| [Local service status](https://github.com/enginsoysal/engacer-os/tree/135251fc5759ee671d2cff474373cd4666ea0ac0/evidence/x36-investigation/services-native) | n/a | Cross-architecture status queries and read-only outputs verified |
| [Dialog and GUI waits](https://github.com/enginsoysal/engacer-os/tree/f16ee2dcc5af340d20f2590580db6959e73549a2/evidence/x36-investigation/dialogs-native) | n/a | Ten QEMU boots with separate dialog, message and input idle checks |
| [Local UI callbacks and Firefox MSI](https://github.com/enginsoysal/engacer-os/tree/130f460514011561a9136d09b7a4eb0f955c46d2/evidence/x36-investigation/localui-native) | n/a | 78 imports resolved, 76 temporary files verified, installation failed |
| [Installer diagnostics](https://github.com/enginsoysal/engacer-os/tree/a7ec1c8e16d89499b7fd75f4bff2480d1979f955/evidence/x36-investigation/diagchild-native) | n/a | 346 traced child returns, exit 2, eight altered logs rejected |
| [Installer directory identity](https://github.com/enginsoysal/engacer-os/tree/ccccdc988087ba3695d33544387947102cfca28a/evidence/x36-investigation/stageparents-native) | n/a | Four accepted independent boots and six rejected measurements. Protected files unchanged. |
| [Full MSI after directory fix](https://github.com/enginsoysal/engacer-os/tree/a2e1d8e3aa0bf25124d63d3b8694b8b8d10b265d/evidence/x36-investigation/stagefault-native) | n/a | Three unresolved imports and child exit 0xc0000005. No installation. |
| [SID data](https://github.com/enginsoysal/engacer-os/tree/29fbdc8b6d01563307bb0d8907abd2d85edef50a/evidence/x36-investigation/siddata-native) | n/a | Four exact reports after rejecting lowercase output. Isolated setup exits 0xffffffff. |
| [Full MSI after SID changes](https://github.com/enginsoysal/engacer-os/tree/686dd3c7660faecebe2ab27a623ef6125b831ee2/evidence/x36-investigation/sidfault-native) | n/a | VERSION.dll failure directly before address-zero fault. No installation. |
| [Process lifetime](https://github.com/enginsoysal/engacer-os/tree/9f2c9b2ea27eb913128ef402892af9eabcc71dc0/evidence/x36-investigation/lifecycle-native) | n/a | Twelve child exits checked against actual file effects. No 1117 observed. |
| [Embedded version data](https://github.com/enginsoysal/engacer-os/tree/45acb8008afcc8d644131b66d565e6da61ec0a2e/evidence/x36-investigation/versionpe-native) | n/a | Neutral values matched. Buffer capacity and localized view differ from Windows. |
| [Incorrect product registration](https://github.com/enginsoysal/engacer-os/tree/5a303bf4f3ab4fa7e24e5237746d28a845dbaa87/evidence/x36-investigation/versionoutput-native) | n/a | Zero of 75 claimed files at destination. Both exits and the registration marker gave a false positive. |
| [Transfer and receipt validation](https://github.com/enginsoysal/engacer-os/tree/58ff9e9e33231e55a621a34e61145c06a55a667e/evidence/x36-investigation/transfer-native) | n/a | Same-volume flags 2 and 3. A fake PE and a real PE produced different outcomes. |
| [MSI without executable](https://github.com/enginsoysal/engacer-os/tree/2c56699685ea75d34f33ff123dc9413eb078435d/evidence/x36-investigation/transferoutput-native) | n/a | Zero exit rejected. No product marker remained. |
| [Native shell copy](https://github.com/enginsoysal/engacer-os/tree/7b74f0b264212091216bc38ebe30d0d1b61fc00c/evidence/x36-investigation/shellcopy-native) | n/a | Four independent boots with 36 altered reports rejected. |
| [Full installer](https://github.com/enginsoysal/engacer-os/tree/0319a7a6a8d7b72f6b0bbc88053c73a65c813e9b/evidence/x36-investigation/shelloutput-native) | n/a | 75 provisional files matched. Two AMD64 processes failed. Independent cold boot confirmed no installation. |
| [AMD64 contract trial](https://github.com/enginsoysal/engacer-os/tree/e4b28b201fd3de447cb85ff3cc4cc3d23ada2c53/evidence/x36-investigation/contract-native) | n/a | Five guest programs. Version read returned success for a short buffer and failed parity. |
| [Time and loaded modules](https://github.com/enginsoysal/engacer-os/tree/6bc6ce5bbd7010ddd337270df39bfeca91bf4dc2/evidence/x36-investigation/runtimeq-native) | n/a | HPET time and caller-only PE handles verified. Fixed address DLL outside range still fails. |
| [Version read retest](https://github.com/enginsoysal/engacer-os/tree/d96827f5689de6cd0c4b8b852185079d83a5569b/evidence/x36-investigation/capfix-native) | n/a | Same MSI and separate i386 checks. Rejected incomplete root value without touching destination. |
| [Formatting and descriptor tests](https://github.com/enginsoysal/engacer-os/tree/992a60542abffa58fc19a735cd76da69a7e2c760/evidence/x36-investigation/contractgroups-native) | n/a | Three mismatched bytes corrected. 27 Windows output cases matched on retest. 47 SID forms verified. |
| [Installer retest and cold boot](https://github.com/enginsoysal/engacer-os/tree/8aa789f81a23a7ca1c74ca36bab21ee5bb0c2b06/evidence/x36-investigation/contractoutput-native) | n/a | Prior 27 reports gone. Two failures with 24 new imports reported per child. Residual metadata remains. |
| [Native startup and UTF-16](https://github.com/enginsoysal/engacer-os/tree/364a30124e9c47e4b01f2da3b4c87d7ae5f11792/evidence/x36-investigation/crtstartup-native) | n/a | Two guest tests on e8dc2861. C locale only. Static inventory for MSVCP140.dll records 66 absent names and eight refusals. |
| [C locale, paths and streams](https://github.com/enginsoysal/engacer-os/tree/9c48ab6ee19b8b12a9f504ecc2a1dc62b9a1273e/evidence/x36-investigation/crtstreams-native) | n/a | 36 AMD64 imports in three boots. 621 mutations rejected. |
| [Hardware math and exponent split](https://github.com/enginsoysal/engacer-os/tree/03fd3e0851185572b973461a0426e1d396bf3125/evidence/x36-investigation/crtfloat-native) | n/a | Six differences on first run. All 300 values matched on retest. |
| [Original MSI, full import diagnostics](https://github.com/enginsoysal/engacer-os/tree/28c615acea76460449aa8e52e4b26aea8d3ae38b/evidence/x36-investigation/nativecrtoutput-native) | n/a | Two processes failed with 20 unresolved imports each plus 24 distinct on-call refusals. No installed product after cold boot. |
| [Buffer state and disk observations](https://github.com/enginsoysal/engacer-os/tree/30056c6814249f2d1643e21e3fea84f8e3c6a6e7/evidence/x36-investigation/crtbuffer-native) | n/a | File sizes 1, 14, 16 and 17 bytes. CPU feature enabled and disabled. |
| [Native calendar and log gamma](https://github.com/enginsoysal/engacer-os/tree/4bf3b4e538345cace5963443c5e5e3c3062e8350/evidence/x36-investigation/crtcalendar-native) | n/a | Calendar retested. 288 math cases, 11 differences from Windows. 674 mutations rejected. |
| [C locale number parsing](https://github.com/enginsoysal/engacer-os/tree/7c47f5868c11bcb6a61ef8c2b057c091bd2ded62/evidence/x36-investigation/crtparse-native) | n/a | 1196 of 1200 fields equal. Four long-tail differences confirmed by exact arithmetic. |
| [DLL and EXE exception filters](https://github.com/enginsoysal/engacer-os/tree/913f79b6a1d21677d563c1bc7e89de9767386f95/evidence/x36-investigation/crtdllfilter-native) | n/a | 96 values matched, 99 mutations rejected. Direct filter calls only. |
| [Original installer and cold boot](https://github.com/enginsoysal/engacer-os/tree/c0b4209839f45f55216444a8b04bb7ca0216d7f3/evidence/x36-investigation/crtdlloutput-native) | n/a | 76 unpacked, 75 copied. Both AMD64 processes returned 1. No registered app, 94 data files remain. |
| [Native C string comparison](https://github.com/enginsoysal/engacer-os/tree/216625366c54d398ad63a9ec9b8eebfb0464a0f8/evidence/x36-investigation/crtstr-native) | n/a | 669 of 670 fields equal. Zero-capacity uppercase call left the buffer untouched. Strict comparison rejected. |
| [Directed rounding, scaling and logarithms](https://github.com/enginsoysal/engacer-os/tree/02c17006a1ceef803ee95cffa0ab0294ecc3d529/evidence/x36-investigation/crtel-native) | n/a | Two callback discrepancies corrected. 557 mutations rejected on retest. |
| [Wide startup and process identity](https://github.com/enginsoysal/engacer-os/tree/a255104ba9a669cd529a397918afaa1cdd898cbe/evidence/x36-investigation/crtwide-native) | n/a | UTF-16 arguments and environment in two processes, 67 mutations rejected. |
| [Integer conversion and heap retries](https://github.com/enginsoysal/engacer-os/tree/cd50a1dba2dc292221de4d3e9216c91bf882d336/evidence/x36-investigation/crtint-native) | n/a | 1136 fields matched on third run. Six real handler calls. Allocator still limits individual requests to 24 MiB. |
| [Direct descriptor writes](https://github.com/enginsoysal/engacer-os/tree/8211dddb30df3069e9bda01c5b69ffbb0265c2a5/evidence/x36-investigation/crtfd-native) | n/a | Four exact files in text and binary modes, 87 mutations rejected. |
| [Native formatting and termination](https://github.com/enginsoysal/engacer-os/tree/d78cc8fba9a8ab31dcc7a22050eb84785d8fb2df/evidence/x36-investigation/crtfmt-native) | n/a | 51 formatting cases and 369 bytes matched on retest. Two independent exit codes and file markers verified. |
| [Thread-local C data](https://github.com/enginsoysal/engacer-os/tree/93f7b6074f84f6959ff2cbb8843d5e99b039674a/evidence/x36-investigation/crtthreadlocale-native) | n/a | Three distinct threads. 67 mutations rejected. |
| [Environment inheritance](https://github.com/enginsoysal/engacer-os/tree/63d4f5beb464a02edd6027310d7af1c04c340660/evidence/x36-investigation/crtcopyenv-native) | n/a | Initially 56 of 83 accepted. All 83 inherited on retest, 774 mutations rejected. |
| [Original MSI, AMD64 execution](https://github.com/enginsoysal/engacer-os/tree/bbfa3b41ed53ae9bd8b6c913ebb201cc1e963273/evidence/x36-investigation/crtnextoutput-native) | n/a | Agent exited 0x8000ffff. Firefox reported three missing imports. No product after cold boot, 94 data files remain. |
| [Native time contract](https://github.com/enginsoysal/engacer-os/tree/002be3c5e327418bd7f41eb257870178cfb9f327/evidence/x36-investigation/crtclock-native) | n/a | Three guest values agreed with FILETIME and the host interval. 27 mutations rejected. |
| [Original MSI, direct Firefox imports](https://github.com/enginsoysal/engacer-os/tree/2ebaf3725d09aff93f058d832095bac3970c86bc/evidence/x36-investigation/crtclockoutput-native) | n/a | 18 missing imports, 75 distinct on-call refusal pairs. Agent exited 0x8000ffff. No product after cold boot. |
| [Detached x86 and AMD64 child processes](https://github.com/enginsoysal/engacer-os/tree/3b2336614cc2bc15e859e0096c6b8306b2ca4512/evidence/x36-investigation/detached-native) | n/a | Six launches, two denials, real pipes, 251 mutations rejected. |
| [C locale strings and streams](https://github.com/enginsoysal/engacer-os/tree/2c73779cc2219c6ff5283ee7e9b6488f5ddd2d03/evidence/x36-investigation/crttextmore-native) | n/a | 65536 code units and two actual files on retest, 466 mutations rejected. |
| [Wide paths and unsigned integers](https://github.com/enginsoysal/engacer-os/tree/1d100678e51b02a2f8fbf4f9d7d1f2959f5cafdb/evidence/x36-investigation/crtpathint-native) | n/a | 60 numeric and 11 path cases. 259 mutations rejected. |
| [Runtime environment changes](https://github.com/enginsoysal/engacer-os/tree/74af455d6bdc7f6c5c8060d5d57f832f274901bd/evidence/x36-investigation/crtputenv-native) | n/a | 80 updates, initial snapshots, 131 mutations rejected. |
| [Native text streams](https://github.com/enginsoysal/engacer-os/tree/6e6fde1306136999bdf2ecf6cea2496844426f65/evidence/x36-investigation/crtsecurefmt-native) | n/a | First run 43/44. Retest 44/44 and eight extra comparisons, 166 mutations rejected. |
| [Original Firefox installer after import changes](https://github.com/enginsoysal/engacer-os/tree/ddd05f42dc775cb6eb77e3a9af1ccc377b72aa04/evidence/x36-investigation/crtfmtoutput-native) | n/a | All 75 core files matched before rollback. Two AMD64 processes faulted. Cold boot found no product and 94 administrative records. |
| [Private page decommit](https://github.com/enginsoysal/engacer-os/tree/09a0954fd99bcf36065a495719081999843c8386/evidence/x36-investigation/decommit-native) | n/a | Two independent process runs. Neighbor data retained, recommitted pages zeroed. 387 mutations rejected. |
| [Two isolated starts](https://github.com/enginsoysal/engacer-os/tree/d80059d48b836bab9d73eb99740279f3f545181d/evidence/x36-investigation/isolatedstartup-native) | n/a | 35 original PE files on a separate disk. Two first-use refusals traced to ntdll memset. 41 mutations rejected. |
| [Original installer after page decommit](https://github.com/enginsoysal/engacer-os/tree/384f77f91ada7f7bab9e9626db3ea292b2d803d4/evidence/x36-investigation/decommitoutput-native) | n/a | The two process faults disappeared. Same call site as the isolated starts. No product after cold boot. 94 records remain. |
| [AMD64 byte operations](https://github.com/enginsoysal/engacer-os/tree/c50da37e84fed9e9762f9c63a1eb9c747fc71099/evidence/x36-investigation/ntmemory-native) | n/a | Five static and dynamic exports. Separate launch then failed on RegGetValueW. 445 mutations rejected. |
| [RegGetValueW](https://github.com/enginsoysal/engacer-os/tree/3da7d53c70473bc654904ba13442fe025c5ae233/evidence/x36-investigation/regget-native) | n/a | 21 Windows comparisons matched on retest, two mismatches and initial test setup error preserved. |
| [One-time initialization](https://github.com/enginsoysal/engacer-os/tree/fce5d58da88f187d9b279e66931fb07cb0aa40cf/evidence/x36-investigation/rtlonce-native) | n/a | Two threads, retry and null context. 91 mutations rejected across function and launch tests. |
| [Reader and writer synchronization](https://github.com/enginsoysal/engacer-os/tree/a043659edb667ce955411e0ff604f0765c2c12ae/evidence/x36-investigation/srw-native) | n/a | Eleven exports, interoperability, timeout, wake and broadcast. 107 negative controls. |
| [MemoryBasicInformation](https://github.com/enginsoysal/engacer-os/tree/65741ceb28dd92fac5699d0692b7d18accd2d5ba/evidence/x36-investigation/ntquery-native) | n/a | 13 checks including rejection of an unmapped provider token. 219 mutations rejected across both tests. |
| [Thread-local errors and performance clock](https://github.com/enginsoysal/engacer-os/tree/9fafc8f644dd0c75725628df614a816fb53dd0ba/evidence/x36-investigation/rtlerror-native) | n/a | Two threads, four native imports. Separate launch failed on a module address. 91 mutations rejected. No observed 1117. |
| [First compiled AMD64 ntdll](https://github.com/enginsoysal/engacer-os/tree/50a73880b700d839e14a80487d4a7290538055ee/evidence/x36-investigation/ntpe-native) | n/a | Guest and build headers and code match. 50 names and ordinals verified, three calls executed. The prior header fault disappeared. |
| [Dual native system libraries](https://github.com/enginsoysal/engacer-os/tree/c4b9ea19492185da9b22f798660893e27cca4764/evidence/x36-investigation/k32pe-native) | n/a | 454 plus 50 exports checked, six calls exercised. Own-process query passed. 3269 mutations rejected across three tests. No observed 1117. |
| [Companion data check](https://github.com/enginsoysal/engacer-os/tree/a93b9695d3b8e9ba8a03747f29bf1bee8e82e9a9/evidence/x36-investigation/startupdata-native) | n/a | Adding only the original 55-byte dependentlibs.list changed the isolated outcome from 255 to 24 reported WSOCK32 import errors. |
| [Native local sockets](https://github.com/enginsoysal/engacer-os/tree/33af42aa0cc1dc2127d84e6437bed4a06bb49705/evidence/x36-investigation/wsockpe-native) | n/a | The original probe failed on two IPv4 conversions and passed unchanged after their implementation. Local transfers only. |
| [File descriptors](https://github.com/enginsoysal/engacer-os/tree/24f2acd96fbc597590e3ecb7d485f9abc0780c4e/evidence/x36-investigation/crtio-nss-native) | n/a | 31 Windows results plus a separate 128-byte V6 disk check. |
| [File status and UTC](https://github.com/enginsoysal/engacer-os/tree/419555849c8e84041ff169d8c1a3297da40ccaea/evidence/x36-investigation/crtdate-nss-native) | n/a | Seven imports checked in the C locale. Other time zones remain outside scope. |
| [Native math](https://github.com/enginsoysal/engacer-os/tree/ee7a4c9bfb915f7de1d4828f51a9657b53c15be0/evidence/x36-investigation/crtmath-nss-native) | n/a | Five exp errno differences corrected. Same 1280 comparisons passed within established tolerances. |
| [Bounded text input](https://github.com/enginsoysal/engacer-os/tree/eb97151f2b8d1c02992e775d64a5518250ac5339/evidence/x36-investigation/crtscan-nss-native) | n/a | 67 ordinary and secure C-locale cases including output guards. |
| [Full MSI on the kernel32 PE build](https://github.com/enginsoysal/engacer-os/tree/2fa66a80d0270492317b3e3e90f938aca7354274/evidence/x36-investigation/k32output-native) | n/a | Failed before the sockets and CRT additions. 75 provisional product files matched. No registration after cold boot. 94 data files remained. |
| [Original library list](https://github.com/enginsoysal/engacer-os/tree/64de8e3bca75a8d9060051a8c4629223e29f0108/evidence/x36-investigation/nssload-native) | n/a | Ten unresolved CRT imports, without a diagnostic cutoff. Exit 1. |
| [Strings and utilities](https://github.com/enginsoysal/engacer-os/tree/d26e1f791d368a4bf1376e7f988795d8d9d5b031/evidence/x36-investigation/crtutils-nss-native) | n/a | After correcting 104 locale differences all 1152 fields matched. Isolated browser start reached gkcodecs.dll and stopped. |
| [Additional math](https://github.com/enginsoysal/engacer-os/tree/8e40c656a851c2981d713040f75035b34d67ab0f/evidence/x36-investigation/crtmath-gk-native) | n/a | 864 results and 256 values after explicit random seeds compared against Windows. |
| [First XUL observation](https://github.com/enginsoysal/engacer-os/tree/ae1cc00be7888053128be2b9cc5869a1f6348a9d/evidence/x36-investigation/xulcutoff-native) | n/a | Exit 1 at the former 24-entry cutoff. The string input regression passed. |
| [Stream and abort retest](https://github.com/enginsoysal/engacer-os/tree/792e939473d3c76a529b692c6b7b7ddd32ff901e/evidence/x36-investigation/crtstream-gk-native) | n/a | Two earlier rejections preserved. Repeated 88 file operations and four child terminations. |
| [XUL import inventory](https://github.com/enginsoysal/engacer-os/tree/44e0d3a8e799974b9d47d27ec7d5e44d48819a34/evidence/x36-investigation/xulimports-native) | n/a | All 1793 static imports enumerated. 114 missing and 120 rejected on call. |
| [RPCRT4 UUID exports](https://github.com/enginsoysal/engacer-os/tree/9f7437edcc04b2e7600edfa466b75653ccfe6e06/evidence/x36-investigation/rpcuuid-native) | n/a | All six exports checked. Exactly five fewer rejected XUL slots. No RPC transport claim. |
| [XUL math](https://github.com/enginsoysal/engacer-os/tree/55f73a0005266a1ca5e351cba52d1f2fc456a46b/evidence/x36-investigation/xulmath-native) | n/a | 3200 independent calls, 85 rejected mutations. No errno discrepancies. |
| [XUL conversions](https://github.com/enginsoysal/engacer-os/tree/0b13ec87f540efd6fa963f51482d837c79cdb996/evidence/x36-investigation/xulconvert-native) | n/a | Four failed comparisons retained. Same MSI after correction matched all 4151 fields. 828 negative controls. |
| [Files and environment](https://github.com/enginsoysal/engacer-os/tree/f388a245560b1490544a93065525b2cb9766fd54/evidence/x36-investigation/xulfs-native) | n/a | 457 fields matched, 461 mutations rejected, independent on-disk content check. |
| [Clock and calendar](https://github.com/enginsoysal/engacer-os/tree/250c49a3e58710993bc9be6975b69fd5c862fd1f/evidence/x36-investigation/xultime-native) | n/a | 3650 fields matched. A missed time bound prompted a stricter check. All 389 mutations then rejected. |
| [Stream state and output](https://github.com/enginsoysal/engacer-os/tree/4bbf70027d074df59424210025ab9f9b68d2ca47/evidence/x36-investigation/xulstdio-native) | n/a | Seven imports tested with file and redirected child output checks. 71 mutations rejected. |
| [Original XUL recheck](https://github.com/enginsoysal/engacer-os/tree/51ec53e36432a142cade126c19d55909f86e3ec5/evidence/x36-investigation/xuldelta-native) | n/a | Exit 1. All 1793 ordinary imports checked. Exactly 25 fewer missing imports. 49 mutations rejected. |
| [Handle and wide output](https://github.com/enginsoysal/engacer-os/tree/0779cd950d860e7cbae0fcf28d1a08ff7665c0a7/evidence/x36-investigation/xulwideio-native) | n/a | Six format failures retained. Identical MSI after correction matched 36 cases and 264 binary bytes. 104 mutations rejected. |
| [Browser after wide output](https://github.com/enginsoysal/engacer-os/tree/5849ef9963bf0b9642cb63c99d2a398d8e3a5dcb/evidence/x36-investigation/xulwidecheck-native) | n/a | Exit 1. Four fewer missing slots. 22 missing and 120 unavailable on call in XUL. 49 mutations rejected. |
| [UTF-16 and paths](https://github.com/enginsoysal/engacer-os/tree/c1882137f8d9c439a3341e30d454876539f953b3/evidence/x36-investigation/xulscanpath-native) | n/a | Four semantic errors and eleven trailing-buffer discrepancies retained. Repeat matched 113 new and 67 existing cases. |
| [Descriptor duplication](https://github.com/enginsoysal/engacer-os/tree/fa206dba15f4a908c80eb25d294efbe20a2be18c/evidence/x36-investigation/xuldup-native) | n/a | Shared positions, stale handles, 128 file bytes and 23 pipe bytes checked. 260 mutations rejected. |
| [Runtime and signals](https://github.com/enginsoysal/engacer-os/tree/56668616bdae05ddd1cea764b31180d4ae04ef69/evidence/x36-investigation/xulruntime-native) | n/a | Eight imports, live MXCSR, two signals, child assertion text and exit 3 checked. 68 mutations rejected. |
| [Logical DPI](https://github.com/enginsoysal/engacer-os/tree/f3a22cae89165dfb31ba24546c22455150578bf7/evidence/x36-investigation/xuldpi-native) | n/a | One 100% monitor. Invalid-handle status differs from the host. No physical panel measurements. |
| [Browser T](https://github.com/enginsoysal/engacer-os/tree/b54b998511a29b7c2104820657d89a756fe16ce8/evidence/x36-investigation/xulthirteen-native) | n/a | Exit 1. Exactly 13 fewer missing XUL slots. 49 mutations rejected. |
| [Property store](https://github.com/enginsoysal/engacer-os/tree/19a59b263b2b02976c9cf201110f45b110663c15/evidence/x36-investigation/xulprops-native) | n/a | 297 checks including COM identity via two routes, 515 mutations rejected. |
| [Bitmap conversion](https://github.com/enginsoysal/engacer-os/tree/eb34119cfb5db951f92bbbf85499c84c38d7bbb0/evidence/x36-investigation/xulwic-native) | n/a | Same MSI on three builds. Differences fell from 21 to one to zero across 858 observations. |
| [Browser U](https://github.com/enginsoysal/engacer-os/tree/a43e51612784914b9d3cf6b2d807c75dc3aca7ef/evidence/x36-investigation/xulfour-native) | n/a | Exit 1. Four fewer missing slots, five missing and 120 unavailable on call. |
| [Device instances](https://github.com/enginsoysal/engacer-os/tree/d6877f6dd7254db44cac4cc56e751caaea2f36aa/evidence/x36-investigation/xulcm-native) | n/a | Two xHCI arrivals and removals, nine events. USB snapshots only. 81 mutations rejected. |
| [Transaction lifecycle](https://github.com/enginsoysal/engacer-os/tree/8c6e11df96289867cbf6b8dadf2d6bbdf1bcbb00/evidence/x36-investigation/xulktm-native) | n/a | 86 checks on unbound transactions only. 515 mutations rejected. |
| [Browser V](https://github.com/enginsoysal/engacer-os/tree/e6387f59fb73b8d5800f17d6d3379b5a00598f13/evidence/x36-investigation/xulzero-native) | n/a | Zero missing ordinary XUL imports. 120 unavailable on call. Delayed GetSecurityInfo lookup failed. 57 mutations rejected. |
| [Handle DACL](https://github.com/enginsoysal/engacer-os/tree/844d9f605f5202e225cbcd2584f67fc73fb197ff/evidence/x36-investigation/xulhandle-native) | n/a | V6 data read/write denial and restoration, 72 checks and 263 mutations rejected. Limited to native regular files. |
| [Browser W](https://github.com/enginsoysal/engacer-os/tree/f9862b97ab1808c014d3f1636fe9aa5934851c57/evidence/x36-investigation/xulhandlecheck-native) | n/a | 118 XUL slots unavailable on call. GetProductInfo in firefox.exe stopped the launch. 52 mutations rejected. |
| [ANSI object calls](https://github.com/enginsoysal/engacer-os/tree/d017b0468caa99cf601e02decb2c6a97859fb124/evidence/x36-investigation/xulansi-native) | n/a | Seven APIs checked using named objects, shared memory and pipe bytes. 175 mutations rejected. |
| [Browser X](https://github.com/enginsoysal/engacer-os/tree/e4010aed510995ca88aeb53e410f85aa55b8e5f9/evidence/x36-investigation/xulansicheck-native) | n/a | Seven binding changes, 111 XUL slots still deferred. Exit 1 at GetProductInfo. |
| [NT path calls](https://github.com/enginsoysal/engacer-os/tree/45dfd408c2c2a63ba987b3b9f95b38fcbd83c24e/evidence/x36-investigation/xulntpath-native) | n/a | Six path inputs, memory ownership and stale handle checks. 128 persisted bytes and 433 mutations rejected. |
| [Browser Y](https://github.com/enginsoysal/engacer-os/tree/b3202bf5a96045018ea396ecdae5b595908fb4e5/evidence/x36-investigation/xulntcheck-native) | n/a | Five further XUL changes. 106 still deferred in XUL and 179 across six modules. Exit 1 at GetProductInfo. |
| [Wait and wake](https://github.com/enginsoysal/engacer-os/tree/8330a02103472d11001d3d03af7a377e70aa6063/evidence/x36-investigation/xulwait-native) | n/a | Four threads and two addresses. Single, broadcast, timeout and invalid input checked. 131 mutations rejected. |
| [WS2 addresses](https://github.com/enginsoysal/engacer-os/tree/90e4cd2ea47bf66a14700ea9cbac42d331f10a53/evidence/x36-investigation/xulwsaddr-native) | n/a | 13 conversion and 12 local lookup cases matched Windows. 515 mutations rejected. IPv6 text only, IPv4 resolver. |
| [Browser Z](https://github.com/enginsoysal/engacer-os/tree/f5b0babb85ddae5fc4df8fad84d77de8a981f064/evidence/x36-investigation/xulwscheck-native) | n/a | Seven XUL and three mozglue changes. 99 XUL slots still deferred. Exit 1 at GetProductInfo. |
| [GlobalReAlloc](https://github.com/enginsoysal/engacer-os/tree/eb03276c5ee7a629af61482d6646ee68bbdf7cbf/evidence/x36-investigation/xulresize-native) | n/a | Both block types relocated and retained data after allocation failure. 1,027 mutations rejected. |
| [Heap locks](https://github.com/enginsoysal/engacer-os/tree/1161c29d2477a1d836f38c9e8b4a57c0d9976820/evidence/x36-investigation/xulheaplock-native) | n/a | Recursive ownership, second-heap progress and wrong-owner rejection. Six byte patterns intact and 515 mutations rejected. |
| [Browser AA](https://github.com/enginsoysal/engacer-os/tree/26dd257d775c026a852ab263a27dcb26119923a4/evidence/x36-investigation/xulheapcheck-native) | n/a | Three XUL bindings changed. 96 still deferred and 166 across six modules. Exit 1 at GetProductInfo. |
| [Thread and pipe ownership](https://github.com/enginsoysal/engacer-os/tree/0457a793bb3ab55962fdfcf3349eaccf1fb8296b/evidence/x36-investigation/xulpid-native) | n/a | Parent and child identities matched serial events and bidirectional transfers. 259 mutations rejected. |
| [Browser AB](https://github.com/enginsoysal/engacer-os/tree/455539df44b057beb7bee03a393a40419ddcaec6/evidence/x36-investigation/xulpidcheck-native) | n/a | Two XUL changes. 94 still deferred and 164 across six modules. Exit 1 at GetProductInfo. |
| [File paths](https://github.com/enginsoysal/engacer-os/tree/8dd02735be07f2f7e05a8eb0c433c685331e81cd/evidence/x36-investigation/xulvolume-native) | n/a | Reopened an extended DOS path, checked 128 persisted bytes and rejected 995 mutations. Projected C: only. |
| [Browser AC](https://github.com/enginsoysal/engacer-os/tree/ef250b57d20d7ca26abd8b6458d77697d4152ff3/evidence/x36-investigation/xulvolumecheck-native) | n/a | Four path bindings changed. 90 still deferred in XUL and 160 across six modules. Exit 1 at GetProductInfo. |
| [File information](https://github.com/enginsoysal/engacer-os/tree/585d238283658966a1b13190787c54b1f95655ae/evidence/x36-investigation/xulinfo-native) | n/a | Three query classes and one resize class. Position preserved through shrink and growth. Reopened and disk data matched, 515 mutations rejected. |
| [Browser AD](https://github.com/enginsoysal/engacer-os/tree/0979309e058db9cf11bec2a8bdfb201665545368/evidence/x36-investigation/xulinfocheck-native) | n/a | Five slots changed across three modules. 88 still deferred in XUL and 155 across six modules. Exit 1 at GetProductInfo. |
| [Copy progress](https://github.com/enginsoysal/engacer-os/tree/61f7d2d48eea93272111afc28164419d51d1c02f/evidence/x36-investigation/xulcopyex-native) | n/a | Seven copy and cancellation scenarios with 153,827 source bytes. The verifier correction and original are both preserved. 523 mutations rejected. |
| [Browser AE](https://github.com/enginsoysal/engacer-os/tree/de6e29a64aaa4e5660c5102028e5880e3424d593/evidence/x36-investigation/xulcopycheck-native) | n/a | One binding changed. 87 still deferred in XUL and 154 across six modules. Exit 1 at GetProductInfo. |
| [Wait callbacks](https://github.com/enginsoysal/engacer-os/tree/1f9e03848c231c94e0bf0e8e8fc47c5528fb5ce5/evidence/x36-investigation/xulpool-native) | n/a | One-shot delivery, signal preservation, callbacks on other threads and measured timeout. 259 mutations rejected. |
| [Browser AF](https://github.com/enginsoysal/engacer-os/tree/20ddddcd0da541552f3ffe875301436554afdc3a/evidence/x36-investigation/xulpoolcheck-native) | n/a | Five XUL and three msvcp140 slots changed. 82 still deferred in XUL and 146 across six modules. Exit 1 at GetProductInfo. |
| [Wait registration](https://github.com/enginsoysal/engacer-os/tree/757e276d5d1f5b3fbb6e2b5716008d44b900f9e2/evidence/x36-investigation/xulregwait-native) | n/a | Six callbacks, completion events and timer cancellation. Original incorrect Sleep expectation preserved. 259 mutations rejected. |
| [Wait regression](https://github.com/enginsoysal/engacer-os/tree/a33c9e84548c32bf7848be290cdc2f8109d82778/evidence/x36-investigation/xulpoolrepeat-native) | n/a | Identical earlier MSI passed on the new wait implementation. 259 mutations rejected. |
| [Browser AG](https://github.com/enginsoysal/engacer-os/tree/10628915ad61f2c5e4dafbd83960d31ef2441469/evidence/x36-investigation/xulregwaitcheck-native) | n/a | Seven changes across three modules. 78 XUL slots still deferred and 139 across six modules. Exit 1 at GetProductInfo. |
| [Registry values](https://github.com/enginsoysal/engacer-os/tree/a19f210e2e87643ceca621e683d241b6258d8f90/evidence/x36-investigation/xulregvalue-native) | n/a | Two cold boots, default and named values, persistent deletion and read-only rejection. 516 mutations rejected. |
| [Browser AH](https://github.com/enginsoysal/engacer-os/tree/5b7ca82a9085ee515e7c2eb8b34b4e37b9404b25/evidence/x36-investigation/xulregvaluecheck-native) | n/a | Two XUL changes. 76 still deferred in XUL and 137 across six modules. Exit 1 at GetProductInfo. |
| [Registry tree](https://github.com/enginsoysal/engacer-os/tree/149a8414eb7b175f64c3d1490df5cafe87b7daaa/evidence/x36-investigation/xulregtree-native) | n/a | Two boots. Branch deletion, null subkey clearing and sibling preservation. 516 mutations rejected. |
| [Browser AI](https://github.com/enginsoysal/engacer-os/tree/b663c3764c60e9ab519b2fc1a1d113429cfa9021/evidence/x36-investigation/xulregtreecheck-native) | n/a | One XUL change. 75 still deferred in XUL and 136 across six modules. Exit 1 at GetProductInfo. |
| [Ordinal text](https://github.com/enginsoysal/engacer-os/tree/40dd087719867ac578c989864e24d586edda6cec/evidence/x36-investigation/xulordinal-native) | n/a | 197 mismatches retained. Identical MSI and oracle then matched 6,586 comparisons with 515 mutations rejected. |
| [Browser AJ](https://github.com/enginsoysal/engacer-os/tree/3d6bc62f8a02abeba6002f825e27a569f02bd500/evidence/x36-investigation/xulordinalcheck-native) | n/a | One XUL change. 74 still deferred in XUL and 135 across six modules. Exit 1 at GetProductInfo. |
| [Date and time](https://github.com/enginsoysal/engacer-os/tree/a29a860307e864ce6ec2a290a55759cca915857c/evidence/x36-investigation/xuldate-native) | n/a | 80 Windows date and time cases matched. Invariant and en-US profiles only. 515 mutations rejected. |
| [Browser AK](https://github.com/enginsoysal/engacer-os/tree/1ebee85ae78c46b4383f393224e9a8533390da85/evidence/x36-investigation/xuldatecheck-native) | n/a | Four XUL changes. 70 still deferred in XUL and 131 across six modules. Exit 1 at GetProductInfo. |
| [Decimal formatting](https://github.com/enginsoysal/engacer-os/tree/7beac9d6d232f7d6a38404c90363191a4ce73eb0/evidence/x36-investigation/xulnumber-native) | n/a | 144 Windows cases matched. Invariant and en-US numbers and currency, 515 mutations rejected. |
| [Browser AL](https://github.com/enginsoysal/engacer-os/tree/662e88696d9de72cec88abd860b6ad0adc342fda/evidence/x36-investigation/xulnumbercheck-native) | n/a | Two XUL changes. 68 still deferred in XUL and 129 across six modules. Exit 1 at GetProductInfo. |
| [Clock profile](https://github.com/enginsoysal/engacer-os/tree/6e6383139605baef348d6943b82fa0d58217f7fa/evidence/x36-investigation/xulzone-native) | n/a | 14 year queries and four clock cases, 515 mutations rejected. UTC only, no DST database. |
| [Browser AM](https://github.com/enginsoysal/engacer-os/tree/04177d651bc19f431334198a26aa3633ff5fb2b9/evidence/x36-investigation/xulzonecheck-native) | n/a | Two XUL changes. 66 still deferred in XUL and 127 across six modules. Exit 1 at GetProductInfo. |
| [COM references](https://github.com/enginsoysal/engacer-os/tree/4784dba445e339d5a9fc057fa6554ff39b8b80f5/evidence/x36-investigation/xulcom-native) | n/a | ShellLink round-trip, MTA lifetime and actual agile method invocation on another thread. 515 mutations rejected. |
| [Browser AN](https://github.com/enginsoysal/engacer-os/tree/8ee94e33ea0af3ccb9fb88f2d653f9f18a0917f9/evidence/x36-investigation/xulcomcheck-native) | n/a | Two XUL changes. 64 still deferred in XUL and 125 across six modules. Exit 1 at GetProductInfo. |
| [Overlapped connections](https://github.com/enginsoysal/engacer-os/tree/9a98990f22cb6e681b17ca672a58f0f0ba917b7c/evidence/x36-investigation/xulover-native) | n/a | Timed waits, cancellation by request and issuing thread, 128 bytes delivered. 515 mutations rejected. |
| [Browser AO](https://github.com/enginsoysal/engacer-os/tree/e9c6fd9c270f541e390de29bb0c2dfc17c333007/evidence/x36-investigation/xulovercheck-native) | n/a | Three XUL changes and one in nss3. 61 still deferred in XUL and 121 across six modules. Exit 1 at GetProductInfo. |
| [File I/O](https://github.com/enginsoysal/engacer-os/tree/f67b7add7c1a5537e379c562b15baacb5bebcb9d/evidence/x36-investigation/xulntio-native) | n/a | Reopen and independent positions. All 12,608 bytes matched on disk after patch and append. 516 mutations rejected. |
| [Browser AP](https://github.com/enginsoysal/engacer-os/tree/15a4d5683fbfea61a9ed7e03c050a8f03b38858b/evidence/x36-investigation/xulntiocheck-native) | n/a | Three XUL changes. 58 still deferred in XUL and 118 across six modules. Exit 1 at GetProductInfo. |
| [Local identifiers](https://github.com/enginsoysal/engacer-os/tree/03b4a05e5d5431ba3616c3985e385a50aed6a38f/evidence/x36-investigation/xulluid-native) | n/a | 480 distinct LUIDs from six threads in two processes, SID text. 515 mutations rejected. |
| [Browser AQ](https://github.com/enginsoysal/engacer-os/tree/1366261a5f0f530054e9ecd35567f8174a266c69/evidence/x36-investigation/xulluidcheck-native) | n/a | Two XUL changes. 56 still deferred in XUL and 116 across six modules. Exit 1 at GetProductInfo. |
| [Volume data](https://github.com/enginsoysal/engacer-os/tree/a17f5478b0290d2bb10c000f282c55cc78437fea/evidence/x36-investigation/xulvolinfo-native) | n/a | Serial compared to disk metadata after two cold boots. 1,028 mutations rejected. |
| [Browser AR](https://github.com/enginsoysal/engacer-os/tree/45ecbb5eda0f86e77583d74ed73023143e572899/evidence/x36-investigation/xulvolinfocheck-native) | n/a | Volume information bound. 55 still deferred in XUL and 115 across six modules. Exit 1 at GetProductInfo. |
| [Registry notifications](https://github.com/enginsoysal/engacer-os/tree/d60960c4aae6334d6f1bde43645aa31b8546d46e/evidence/x36-investigation/xulnotify-native) | n/a | Two failures preserved. Identical MSI passed after separator fix. 519 mutations rejected, including injected I/O errors. |
| [Browser ASB](https://github.com/enginsoysal/engacer-os/tree/2ad24c051a5239659cfccfe0d1ce07f890024bd3/evidence/x36-investigation/xulnotifycheck-native) | n/a | Registry notifications bound. 54 still deferred in XUL and 114 across six modules. Exit 1 at GetProductInfo. |
| [Scheduler view](https://github.com/enginsoysal/engacer-os/tree/adaa2689dd6c75248e0b8c7d22098844f4c10876/evidence/x36-investigation/xulcpu-native) | n/a | One worker, CPU mask and interactive session, buffer and handle errors. 515 mutations rejected. |
| [Browser AT](https://github.com/enginsoysal/engacer-os/tree/780cd064005f79ba7037c44a29b8775f01b078a6/evidence/x36-investigation/xulcpucheck-native) | n/a | CPU and session queries bound. 52 still deferred in XUL and 112 across six modules. Exit 1 at GetProductInfo. |
| [File names](https://github.com/enginsoysal/engacer-os/tree/90c7481d8823b58354506d631a20f17733dfd88e/evidence/x36-investigation/xulntopen-native) | n/a | Two NT paths to the same V6 document, object name and disk bytes checked. 515 mutations rejected. |
| [Browser AU](https://github.com/enginsoysal/engacer-os/tree/d75d77baad4ac0180a8d95924dc9d9bf0a25a704/evidence/x36-investigation/xulntopencheck-native) | n/a | Two changes each in XUL and firefox.exe. 50 still deferred in XUL and 108 across six modules. Exit 1 at GetProductInfo. |
| [File namespace](https://github.com/enginsoysal/engacer-os/tree/f92882c78b1f1cd47dc6b3d5f82f128a5b304e58/evidence/x36-investigation/xulntdir-native) | n/a | Read a V6 document via the enumerated device. 515 mutations rejected. |
| [Browser AV](https://github.com/enginsoysal/engacer-os/tree/7af7e9d74d8e2f45ecea14279f55b8bdd41bae08/evidence/x36-investigation/xulntdircheck-native) | n/a | Directory query and open bound. 48 still deferred in XUL and 106 across six modules. Exit 1 at GetProductInfo. |
| [Function tables](https://github.com/enginsoysal/engacer-os/tree/e40449a988d28b67a77360a6eeb8a968dafa187c/evidence/x36-investigation/xulgrow-native) | n/a | Growth, deletion, stale references and simulated virtual unwind. 515 mutations rejected. |
| [Browser AW](https://github.com/enginsoysal/engacer-os/tree/7dbf16c30a0d3607b844a64fa64dda1e6afc1ec3/evidence/x36-investigation/xulgrowcheck-native) | n/a | Table registration bound. 47 still deferred in XUL and 105 across six modules. Exit 1 at GetProductInfo. |
| [Stack capture](https://github.com/enginsoysal/engacer-os/tree/b932cb2c11c89b566b25f4d8aa912972c1835729/evidence/x36-investigation/xulstack-native) | n/a | Three actual return addresses checked against the test image in both modules. 515 mutations rejected. |
| [Browser AX](https://github.com/enginsoysal/engacer-os/tree/ca26ab0550af8de1303bd554fa2d1d00701053c2/evidence/x36-investigation/xulstackcheck-native) | n/a | Four stack capture bindings including an API set. 46 deferred in XUL and 101 across six modules. Exit 1 at GetProductInfo. |
| [Symbols](https://github.com/enginsoysal/engacer-os/tree/b5ee6990e6eb815544712a8cd6e617e906a0afbf/evidence/x36-investigation/xulsym-native) | n/a | Two loaded exports, addresses, displacements and cleanup. 515 mutations rejected. |
| [Browser AY](https://github.com/enginsoysal/engacer-os/tree/c9c6a4e385b5ee8d4e4d5cddee5b716db138a24d/evidence/x36-investigation/xulsymcheck-native) | n/a | SymFromAddr bound. 45 still deferred in XUL and 100 across six modules. Exit 1 at GetProductInfo. |
| [WS2_32 PE](https://github.com/enginsoysal/engacer-os/tree/a698f9311c0a24ea421deea35ab53b87a3308de6/evidence/x36-investigation/xulwspe-native) | n/a | All 774 code bytes matched; three buffers delivered as one 128-byte private loopback datagram. 515 mutations rejected. |
| [Browser AZ](https://github.com/enginsoysal/engacer-os/tree/b74e92168248b35625c6c5a1fd59d03e4e5b2cc2/evidence/x36-investigation/xulwspecheck-native) | n/a | Four WS2_32 bindings changed. 41 still deferred in XUL and 96 across six modules. Exit 1 at GetProductInfo. |
| [Geography](https://github.com/enginsoysal/engacer-os/tree/384ec2e529c70a06259c2b54db5b48f0406c81e1/evidence/x36-investigation/xulgeo-native) | n/a | Nine supported nations, 54 reference values and private registry changes. 515 mutations rejected. |
| [Browser BA](https://github.com/enginsoysal/engacer-os/tree/8d51c74b8a1f5b8f9ce23e870c8406506e015dcb/evidence/x36-investigation/xulgeocheck-native) | n/a | Two geography imports bound. 39 still deferred in XUL and 94 across six modules. Exit 1 at GetProductInfo. |
| [Package identity](https://github.com/enginsoysal/engacer-os/tree/6b1c42498035c027c39efd553c292968058f4036/evidence/x36-investigation/xulpackage-native) | n/a | Regular profile MSI without identity, signed test package in separate QA profile. Full name and AUMID matched Windows. |
| [Browser BB](https://github.com/enginsoysal/engacer-os/tree/7106bfdae26a57ba3761c9715d7b44c2b862f1e6/evidence/x36-investigation/xulpackagecheck-native) | n/a | Two XUL changes. 37 still deferred in XUL and 91 across six modules. Exit 1 at GetProductInfo. |
| [File replacement](https://github.com/enginsoysal/engacer-os/tree/3171bdff2ec63ba33f982c6b533d7eddb7321b96/evidence/x36-investigation/xulreplace-native) | n/a | Same MSI after a failed fixture link. Both A and W preserved timestamps and payloads across two boots. 1,028 mutations rejected. |
| [Browser BC](https://github.com/enginsoysal/engacer-os/tree/6ff2c7530ae9e2199b3ad1ffc08ce13408df8754/evidence/x36-investigation/xulreplacecheck-native) | n/a | ReplaceFileA now binds. 36 still deferred in XUL and 90 across six modules. Exit 1 at GetProductInfo. |
| [Debug messages](https://github.com/enginsoysal/engacer-os/tree/91ac98a52bd50d2ab1a8902de6f7ef7c2bc51506/evidence/x36-investigation/xuldebug-native) | n/a | Ten ANSI and UTF-16 diagnostic records checked separately from stdout on an opt-in trace build. 519 mutations rejected. |
| [Browser BD](https://github.com/enginsoysal/engacer-os/tree/99b60b5c2f93d17a9d67746882a83a58d32996d7/evidence/x36-investigation/xuldebugcheck-native) | n/a | OutputDebugStringA now binds in XUL and NSS. 35 still deferred in XUL and 88 across six modules. Exit 1 at GetProductInfo. |
| [Current process working set](https://github.com/enginsoysal/engacer-os/tree/0e18456755cf5a72a97c17ab82d178ab004ae8bd/evidence/x36-investigation/xulworking-native) | n/a | Page addresses and protection checked across three snapshots. Count fell from 500 to 497 on release. 515 mutations rejected. |
| [Browser BE](https://github.com/enginsoysal/engacer-os/tree/ea015538c2abe5b3df41c51e3a3b27aab05cf71b/evidence/x36-investigation/xulworkingcheck-native) | n/a | K32QueryWorkingSet now binds. 34 still deferred in XUL and 87 across six modules. Exit 1 at GetProductInfo. |
| [Process cycles](https://github.com/enginsoysal/engacer-os/tree/5d327603f487950e71644427ee6fb88bb13d4f44/evidence/x36-investigation/xulcycle-native) | n/a | Two computations across two threads. Six increasing samples including worker closure. 515 mutations rejected. |
| [Browser BF](https://github.com/enginsoysal/engacer-os/tree/9471c0db15367c04fccb0bb10211a1bcd44f0fd9/evidence/x36-investigation/xulcyclecheck-native) | n/a | QueryProcessCycleTime now binds. 33 still deferred in XUL and 86 across six modules. Exit 1 at GetProductInfo. |
| [Process scheduling](https://github.com/enginsoysal/engacer-os/tree/90bab39ac5e6f294b2d978988e80fb16045dd78f/evidence/x36-investigation/xulpriority-native) | n/a | Child work counts 20, 40, 60, 80, 100, back to 20 with constant parent workload. 515 mutations rejected. |
| [Browser BG](https://github.com/enginsoysal/engacer-os/tree/1a230df9762ec946bce31597a2bc272c3c9e1b71/evidence/x36-investigation/xulprioritycheck-native) | n/a | SetPriorityClass now binds. 32 still deferred in XUL and 85 across six modules. Exit 1 at GetProductInfo. |

Current limits include fixed local memory blocks, 23 English system messages, UTF-8 for both ANSI and OEM, one Windows scheduling context, 1 MiB per committed RAM section, a shared 128 MiB i386 allocation arena and limited i386 C++ EH3 support for the tested typed and catch-all paths. Rethrow and complex class copies remain open. The standalone i386 Windows reference terminated with an unhandled exception. The FDIV and CRT diagnostics reports link to the rejected stack and rendering builds. The individual reports describe negative controls and any test-harness corrections. The process creation report retains both rejected builds where i386 parent waits failed.

**X36.10 · Native startup confirmed for two original installer helpers.** Independent QEMU CPU traces show the original Firefox and Thunderbird helpers running in 32-bit user mode. Reviewed installation helpers can fill a code page before first execution. Once executed, that page is read-only. Both helpers loaded a module, then failed to find a function. Neither product installed. No storage error 1117 appeared in four developer boots. X35 remains the download. [CPU evidence and limitations](https://github.com/enginsoysal/engacer-os/tree/b146722b5d32b21280eb245a0c18d3a74ee7fa01/evidence/x36-investigation/native-seal)

**Earlier X36 experiment · File timestamps after a cold boot.** The independent QEMU test verified 22 observations on each architecture. Reading the guest disks confirmed that changing one timestamp preserved the other two and all 7,336 file bytes. No error 1117 appeared in the four boots. The nested installer now resolves 42 of 165 direct imports. Firefox installation remains blocked. [Evidence, negative controls and limits](https://github.com/enginsoysal/engacer-os/tree/fae78310a29d2a2f58ddabe940ef98b1a86c5cda/evidence/x36-investigation/filetime-native)

**Earlier X36 experiment · Text conversion and file times.** In four QEMU development boots, fixing a short-buffer error raised agreement between x86 and x64 from 145 to 149 of 149 cases. Both still differ from the Windows reference in 13 cases. The strict comparison fails. No storage error 1117 was observed. That build resolved 41 of 165 direct imports. Firefox installation remains blocked. [Before and after, source and remaining differences](https://github.com/enginsoysal/engacer-os/tree/036bb7ef1d3ade0efeb43de2a8ce55216d7359c3/evidence/x36-investigation/text-native)

**Earlier X36 experiment · Shared x86 and x64 functions.** Four QEMU development boots compared two pairs of programs built from the same source. The first pair matched all 304 expected results per architecture. The second agreed on 38 of 39 observations, including file operations. An invalid process-status output pointer still produces different errors. No storage error 1117 appeared in those logs. That build resolved 36 of 165 direct imports in the nested Firefox installer. At that point its outer helper was blocked. [Measurements, limitations and source](https://github.com/enginsoysal/engacer-os/tree/61e87a40364625c4c2730b8be95ba4d3d2635707/evidence/x36-investigation/shared-native)

**Earlier X36 experiment · Loading a DLL on first use.** A native i386 test in QEMU resolved two functions on first use and reused their addresses across eight cycles. A separate program requesting a missing export stopped with error 127. The original Firefox MSI still stopped at review with error 50. At that revision the nested installer had 144 direct imports without built-in bindings. These runs used cloned development disks. [Results and independent evidence](https://github.com/enginsoysal/engacer-os/tree/d513194fd6fde651b43956b9bcd99749b3c7cdf0/evidence/x36-investigation/delay-native)

**X36 development · Native i386 memory allocation.** Two QEMU test applications used Engacer's own implementation of the C functions malloc and free. The first completed 4,097 allocation cycles with 8,205 stack checks. The second detected a deliberately changed byte and stopped with exit code 74. Neither log showed error 1117. All five direct import names of the original Firefox helper now resolve in a host inventory. These tests do not demonstrate Firefox installation. [Test results and limits](https://github.com/enginsoysal/engacer-os/tree/62220a4811e11efc8272e9acdf703e07de81e71d/evidence/x36-investigation/crt-native)

**X36.10 · Native 32-bit startup at a fixed address.** In QEMU, Engacer started a test program that requires address 0x400000 and has no relocation table. A second build at 0x580000 installed but failed to start, as expected. These tests used development kernels on cloned disks. X35 remains the download.

**Earlier review-only build.** The original Firefox MSI could be staged and removed. That build refused the helper before startup. The earlier interpreter experiment has been removed. There is no X36 release ISO.

[Native loader tests and limitations](https://github.com/enginsoysal/engacer-os/tree/d72df1da2a720a659394492c6eec36c7df8a1a96/evidence/x36-investigation/fixed-native) · [Independent guest evidence](https://github.com/enginsoysal/engacer-os/tree/d72df1da2a720a659394492c6eec36c7df8a1a96/evidence/x36-investigation/fixed-native/qemu) · [MSI action review](https://github.com/enginsoysal/engacer-os/tree/39595f2b63b649777894a268c67e4bdbea2af072/evidence/x36-investigation/action)

**Earlier X36 development build · text conversion.** A new 64-bit Windows test program was installed from its own MSI in QEMU. All 22 UTF-16 to UTF-8 conversion cases matched expectations. The Firefox MSI on a separate clean guest still stopped in review. The development ISO is not a release. X35 remains the download.

A historical 32-bit interpreter experiment stopped at the request for LoadLibraryW. Test programs compiled without SSE exercised conversion via static and dynamic calls. Earlier builds with XMM instructions stopped with interpreter exceptions. The recorded logs showed no storage error 1117. None of these tests demonstrates installation of Firefox.

[Independent guest records and limitations](https://github.com/enginsoysal/engacer-os/tree/c1f289d5fe4581bc4f6fb613de566f234c0a8b2e/evidence/x36-investigation/runtime) · [Earlier interpreter trials](https://github.com/enginsoysal/engacer-os/tree/3dc039367a70109a3465591f798cd7ca65666fdc/evidence/x36-investigation/interpreter)

Double-clicking the signed Firefox 160.0.1 x64 MSI in a fresh X35 guest opens Windows Apps. The selected installer action uses a 32-bit helper. **Stage only** copies the helper temporarily. Windows Apps returns error 50 and Firefox remains uninstalled.

The X36.1 development build passed a private x86 page-protection trial in QEMU. The original Mozilla MSI still stopped in preview on a separate clean copy of the same installation. Its first helper requests writable executable sections before it can call VirtualProtect. That build refused those sections. One static system import was unresolved in this helper and 144 of 165 in the nested installer. These are binding counts, not runtime calls. X35 remains the current download.

[Read the X36.1 report, screenshots, logs and import inventory](https://github.com/enginsoysal/engacer-os/tree/484fefa26a6d6f48a5f8c7e52c61f0fd0ac48cc9/evidence/x36-investigation/pages)

**Earlier x64 release [2612.14.4](https://github.com/enginsoysal/engacer-os/releases/tag/2612.14.4).** QEMU verified a cancelled and a completed 500 MiB HTTPS transfer through Downloads. See the [acceptance report](../../evidence/2612/14-4/release-acceptance.json). Original 7-Zip GUI extraction has its own [2612.14 scope](../milestones/2612-14.md). The physical Dell retest is pending.

**Earlier native release [M14.12 revision 3](https://github.com/enginsoysal/engacer-os/releases/tag/m1412-v0.14.12-r3).** The standard ISO passed installation and two disk-only starts in QEMU and VMware. The qualified Windows x64 scope includes standalone EXE setup and recovery, private storage, and migration and repair under an explicit app owner. [Native acceptance](../../evidence/M14/12/development/qemu-private-x86-candidate-x64-lifecycle.json) and [Windows app guide](../handbook/windows-dependencies-m1412.md).

The [M14.12 milestone](../milestones/m14-12.md) tracks the full scope and evidence. Public website readback is tracked separately.

## Historical M14.8 qualification

 M14.8 native/source/media qualification passes: 105 native and 41 supporting host groups across 147 campaign tasks, including actual VMware installation and two independent starts. Original SumatraPDF 3.6.1 x64 EXE GUI installation, cold removal and cold reinstall pass. Both installation cycles verify four original payloads and two actual shortcuts. The PDF reader itself remains unqualified. Previous 7-Zip and Notepad++ MSI scopes are retained.

Build fdb650a0e4cff632bd4945cc1b024567, compiled source bd12730bf19eee5a4ab496d798a7c0435728fed0, 825 exact inputs. [Acceptance](../../evidence/M14/8/acceptance-results.json), [resources](../../evidence/M14/8/resources.json), [stage](../milestones/m14-8.md), [install](../handbook/install-m148.md).

Arbitrary EXE/MSI installers, the PDF reader, Notepad++ editor, full graphical archive tasks and Firefox execution remain unqualified. The fixtures are not the full product scope. M14.9 contract and reference work is complete. M14.11 native qualification and GitHub delivery are complete. Website readback is tracked separately. M14.13 device and driver work is in development. M14.14 through M14.16 remain planned.

All twenty GitHub release assets were independently downloaded and verified, including ZIP CRC and the embedded ISO. Native homepage Save remains blocked by the reproduced BrixCanvas website-read error; articles synchronize from GitHub. Complete public content checks are recorded separately; a stale homepage is not counted as successful publication. See [combined platform findings](../maintenance/brixcanvas-feedback-m14.txt).

**Completed design stage: [M14.9](../milestones/m14-9.md).** The owner resumed work on 26 November 2026. The v1 contract and initial reference observation are available. [Approved plan](../milestones/m14-consolidated.md).


**Approved planning update (23 November 2026):** future Windows apps receive
one independent directory with private DLL/runtime/helper copies and registry;
no cross-app dependency sharing. Automatic missing-component assistance,
right-click Add dependency and ordinary installer Advanced targeting share one
owner-bound lifecycle. This is a plan, not a shipped M14.8 feature.
[Architecture](../architecture/windows-app-environments.md), [M14 stages](../milestones/m14-consolidated.md), [M15](../milestones/m15.md), [M16](../milestones/m16.md). Native release/qualification stays M14.8. The current authorization covers M14.9 contracts and reference laboratory work.

## Historical M14.7 delivery

**M14.7 native/source/media qualification passes.** M14.7 native/source/media qualification passes on build `1fb03f1b582d4d153441b6b5ca40da06`, compiled source `ad9ea25eea112dddb662c506c7631989b63b78b3` and 765 exact inputs. All 138 campaign tasks pass, covering 98 native and 39 supporting host groups plus starter preparation. Original 7-Zip and Notepad++ default/French MSI install/remove/reinstall, 217 original Notepad++ payloads, 76 durable registry readbacks, actual WiX bodies, changed-file preservation, ordinary cancellation, source-free recovery, compact/ordinary/actual 4K regressions and actual enabled-device VMware installation/two independent starts pass. Native managed task retention is zero after the documented first-use caches. Public M14.7 delivery passes within the owner-approved content/layout scope: twenty independently downloaded assets, 604 pages, 391 exact-source articles and 4531 links; zero known broken targets and twelve unverified external references. Advanced BrixCanvas search/navigation remains reported and unqualified. The Notepad++ editor and Sumatra original-app tasks remain unqualified.

[Acceptance](../../evidence/M14/7/acceptance-results.json), [resource scopes](../../evidence/M14/7/resources.json), [current gates](../milestones/m14-7.md), [install](../handbook/install-m147.md), [Windows MSI tasks](../handbook/windows-m147.md), [release scope](../releases/m147-v0.14.7.md).

M14.7 qualifies original 7-Zip and Notepad++ x64 MSI installation, removal, reinstallation and guided recovery within the tested bounded profiles. Required original WiX copy/delete bodies execute natively. Notepad++ editor use, Sumatra installation/interface, full original GUI archive tasks and Firefox execution remain unqualified. The pinned originals remain mandatory regression fixtures in the broader x64 scope. The approved future plan is M14.9-M14.16; final integrated optimization is M14.16.

## Historical M14.6 delivery

M14.6 remains immutable: 76 native/19 host groups, 96 tasks, twenty independently verified downloads and public content checks covering 594 pages, 385 exact-source articles and 4383 links. [Publication receipt](../../evidence/M14/6/publication-results.json). Missing advanced BrixCanvas search/navigation remains reported and unqualified.

## Historical M14.5 delivery

M14.5 remains immutable with 60 native/13 host groups and twenty independently verified assets. Its completed website audit covers 588 pages, 379 exact-source articles and 4307 links, with zero known broken targets and twelve explicitly unverified external references. [Historical closure](../../evidence/M14/5/publication-results.json).

## Historical M14.4 delivery

M14.4 remains immutable within M14-STAGE4-VM-v1, with 47 native/eight host groups, twenty independently verified assets and 569 checked pages. Its original failed advanced platform controls remain preserved under the explicit owner exception. [Historical closure](../../evidence/M14/4/publication-results.json).

## Historical M14.3 delivery

**M14.3 exact-source native qualification passes within M14-STAGE3-VM-v1.** All 29 native groups and five supporting host groups pass on build `ee751b3d701e676254defe24d88acf67`, with 642 matching compiled inputs. The selected Unicode paths/search, shared files/locks, persistent user registry, inherited environments/temporary files and file-owned metadata pass alongside the full prior runtime lifetime/exception regressions. The exact enabled-device VMware ZIP installs, restarts with ISO retained and starts twice without it. Compact/ordinary/actual 4K profiles pass. [Native acceptance](../../evidence/M14/3/acceptance-results.json), [resources](../../evidence/M14/3/resources.json).

**Historical native release: [M14.3](https://github.com/enginsoysal/engacer-os/releases/tag/m143-v0.14.3).** Complete actual website verification passes: 555 pages, 359 exact-source articles and 4,063 links, with zero known broken targets and 12 explicitly unverified external references. All twenty public assets are independently downloaded and verified. [Publication receipt](../../evidence/M14/3/publication-results.json). [Install](../handbook/install-m143.md), [first day](../handbook/first-day-m143.md), [Windows files/settings](../handbook/windows-m143.md), [release scope](../releases/m143-v0.14.3.md). Original 7-Zip console/MSI remains the supported app profile; Notepad++/Sumatra remain inspection-only and Firefox remains download-only. M14.15 blocks final release on whole-system CPU/RAM/storage optimization. [Stage gates](../milestones/m14-3.md).

## Historical M14.2 delivery

**M14.2 native qualification passes within M14-STAGE2-VM-v1.** Private parent/child lifetimes, threads/TLS, shared synchronization, atomic mixed waits and the documented AMD64 hardware-fault/C exception profile pass exact-source native tests. The exact enabled-device VMware ZIP installs, restarts with its ISO retained and starts twice without the ISO. Compact 128-MiB, ordinary and actual 4K profiles pass. [Native acceptance](../../evidence/M14/2/acceptance-results.json), [resource accounting](../../evidence/M14/2/resources.json).

**Historical native delivery: [Engacer OS M14.2](https://github.com/enginsoysal/engacer-os/releases/tag/m142-v0.14.2).** Complete actual website verification passes: 545 pages, 352 exact-source articles and 3,932 links, with zero known broken targets and 12 explicitly unverified external references. [Publication receipt](../../evidence/M14/2/publication-results.json). [Install](../handbook/install-m142.md), [Windows tasks and browser downloads](../handbook/windows-m142.md), [release scope](../releases/m142-v0.14.2.md). Notepad++/Sumatra remain inspection-only. Firefox remains download-only; arbitrary Windows GUI/installers are unsupported. M14.16 is the approved final integrated optimization/release gate. Earlier qualified M14.1 media and its complete publication receipt remain immutable.

**M13.0-M13.13 complete within the recorded and owner-revised scopes.** The owner accepted ninety minutes; actual observation reached 108.78 minutes. The original eight-hour/two-hour gates were stopped and did not pass. This is development media with named virtual scope, not universal stability or unlimited uptime.

**Historical M13.13 delivery: [Engacer OS M13.13](https://github.com/enginsoysal/engacer-os/releases/tag/m1313-v0.13.13).** [Install in VMware](../handbook/install-m1313.md), [first day](../handbook/final-m1313.md), [saved work and stability](../handbook/stability-m1313.md), [exact release scope](../releases/m1313-v0.13.13.md). Separate exact-candidate tasks verify real installation, retained-ISO startup, saved/dirty data, independent disk-only starts, constrained/4K resources, screensaver behavior and labelled recovery. Twenty public assets are independently downloaded and verified. Fixed desktop state remains 557,516 bytes; measured completed tasks retain zero managed pages. Actual final website delivery passes: 512 pages, 331 exact-source articles and 3,656 links, zero known broken targets and 13 explicitly unverified external references. [Publication receipt](../../evidence/M13/13/publication-results.json).

**Historical observations remain preserved.** M13.7/M13.8 natural-freeze causes are not independently established. The owner attributes their issue to their laptop. Labelled injected recovery is not reproduction of that historical cause. M13.12's fourteen-controller matrix and original supported MSI lifecycle remain historical integration evidence, not repeated M13.13 matrix/MSI checks.


Updated 21 November 2026.


M13.0 is complete within its design-and-portal scope: thirteen ordered stages, six original concepts, a tested search prototype and the live task-first documentation portal. Its design prerelease has no native ISO. Production same-page search and task article navigation are implemented in M13.1 and pass desktop/mobile public checks. M13.1 native and public delivery is complete; M13.2 native and public delivery is complete; M13.3 native and public delivery is complete; M13.4 native and public delivery is complete; M13.5 native and public delivery is complete; M13.6 native and public delivery is complete; M13.7 native and public delivery is complete; M13.8 native and public delivery is complete; M13.9 native and public delivery is complete; M13.10 native and public delivery is complete; M13.11 native and public delivery is complete; M13.12 native and public delivery is complete; M13.13 native and actual public delivery is complete within the owner-revised scope. The historical M13.0 public baseline passes: 432 pages, 275 exact-source articles and the saved responsive homepage. [Publication receipt](../../evidence/M13/0/publication-results.json).

**M12.18 / 0.12.18 passes M12-STAGE18-VM-v1 native qualification.**
[Install](../handbook/install-m1218.md), [Final desktop guide](../handbook/final-m1218.md),
[release scope](../releases/m1218-v0.12.18.md), [exact-source acceptance](../../evidence/M12/18/acceptance-results.json).

The final frozen media bind 599 compiled inputs and 184 native task/profile checks.
Fourteen fresh enabled-device VMware profiles cover SATA, IDE, supported SCSI
and NVMe; the original supported 7-Zip console MSI lifecycle verifies 106 payloads.
Real setup, independent startup, desktop/Files/USB/dialogs/Start/taskbar/Settings,
error/recovery, keyboard/accessibility and compact/150%/physical 4K tasks pass.
Twelve fresh concurrent BIOS/AHCI installations and 24 disk-only starts pass;
the older failure trigger is not claimed identified or universally fixed.

Fixed shell state remains 553,452 bytes (+0), fonts are unchanged and completed
tasks retain zero managed pages. The 64-MiB boot-attached USB profile remains
an explicit unqualified loader refusal. Named VM scope is separate from universal
hardware, GPU 3D or general Windows compatibility. Agent review is not a human study.

Complete public delivery passes: twenty downloads, 406 pages and 2,853 HTTP links, native homepage Save and desktop/mobile/manual/download/search/archive verification. [Public receipt](../../evidence/M12/18/publication-results.json). **M12.0-M12.18 is complete.** Earlier receipts remain immutable.

**Previous M12.6 / 0.12.6 passes M12-STAGE6-VM-v1.**
[Install](../handbook/install-m126.md), [Files views](../handbook/files-m126.md),
[release scope](../releases/m126-v0.12.6.md),
[acceptance](../../evidence/M12/6/acceptance-results.json).
581 compiled inputs, ten native journeys, actual 150%/4K complete-name profiles,
twelve cached/full comparisons and exact enabled-device VMware/BIOS install and
ordinary starts pass. Native metadata, ordering, selection, minimum layout,
light/dark USB, detach and persisted choices are checked. Fixed shell state is
545,636 bytes, 16 above M12.5; tasks retain zero managed pages. [Public release/site
proof](../../evidence/M12/6/publication-results.json) passes: twenty downloads,
325 pages and 2,244 links. M12.7 subsequently followed. Existing menu, HiDPI cursor and BIOS/AHCI
carry-forward observations remain open for their named later stages. USB sort
is unavailable; no universal hardware or Windows claim follows from this stage.

**Previous M12.5 / 0.12.5 passes M12-STAGE5-VM-v1.**
[Install](../handbook/install-m125.md), [Files navigation](../handbook/files-m125.md),
[release scope](../releases/m125-v0.12.5.md),
[acceptance](../../evidence/M12/5/acceptance-results.json).
579 compiled inputs match Git. Ten native journeys cover the common navigation
frame, page/history restoration, actual USB data, long addresses, independent
windows and detach/replacement identity. Compact light/dark, actual 150%/4K,
twelve cached/full comparisons, exact enabled-device VMware and separate BIOS
install/ordinary starts pass. Fixed shell state is 545,620 bytes, 1,408 above
M12.4; native tasks retain zero managed pages. [Public release/site proof](../../evidence/M12/5/publication-results.json) passes:
twenty downloads, 321 pages and 2,225 links. M12.6 subsequently followed. Shared-menu fitting and the HiDPI cursor observation
remain M12.14/M12.16 follow-ups; the earlier BIOS/AHCI observation remains open
for M12.18. No universal hardware or Windows claim follows from this stage.

**Previous M12.4 / 0.12.4 passes M12-STAGE4-VM-v1.**
[Install](../handbook/install-m124.md), [window controls](../handbook/windows-m124.md),
[release and retained limits](../releases/m124-v0.12.4.md),
[acceptance](../../evidence/M12/4/acceptance-results.json).
576 compiled inputs, nine native window journeys and twelve cached/full
comparisons pass. Caption geometry/state, active/inactive frames, all resize
edges, keyboard/menu commands, unsaved close and modal-owner protection are
checked on real installs, ordinary disk starts and actual 150%/4K displays.
The exact enabled-device VMware starter and separate QEMU SATA/UEFI and BIOS
paths install and start independently. Fixed shell state grows 16 bytes over
M12.3; tasks retain zero extra managed pages. [Public media and full website
verification](../../evidence/M12/4/publication-results.json) pass: twenty downloads,
315 pages and 2,155 discovered links. M12.5 subsequently followed. Shared-menu footer fitting
and the HiDPI cursor observation are carried to M12.14/M12.16. The earlier
BIOS/AHCI observation remains open for M12.18.


**Previous M12.3 / 0.12.3 passes M12-STAGE3-VM-v1.**
[Install M12.3](../handbook/install-m123.md), [desktop/shortcut guide](../handbook/desktop-m123.md),
[release and retained limits](../releases/m123-v0.12.3.md),
[acceptance](../../evidence/M12/3/acceptance-results.json).
574 compiled inputs, seventeen native icon comparisons and twelve cached/full
comparisons pass. Native tasks cover real files/references/pins, recycle/Restore,
overflow, independently hidden/restored icons and empty-desktop recovery. The
exact enabled-device VMware starter, QEMU SATA/UEFI and BIOS install and start
independently; actual 150%/4K, stored guide/preferences and idle are checked.
Fixed desktop state grows 32 bytes over M12.2; tasks retain zero extra pages.
[Public release/site closure](../../evidence/M12/3/publication-results.json)
passes: twenty downloads, 311 pages and 2,097 discovered links, with current-source
guides and native desktop/mobile homepage verification. The earlier
M12.2 concurrent BIOS/AHCI timeout remains open for M12.18.

**Previous M12.2 / 0.12.2 passes M12-STAGE2-VM-v1.**
[Install M12.2](../handbook/install-m122.md), [recognize icons](../handbook/icons-m122.md),
[scope/checksums and retained BIOS observation](../releases/m122-v0.12.2.md),
[acceptance](../../evidence/M12/2/acceptance-results.json).
573 compiled inputs match Git. There are 57 original icons with 2,443 shared
read-only bytes, a 512-byte transient row and no raster cache. All 114 native app
and twelve file/USB comparisons match exactly; twelve cached/full movement
comparisons pass. Real 150%/4K, focus/scrolling, idle and no retained pages are
checked. The exact enabled-device VMware starter and separate QEMU journeys
install, reset and start independently. One initial concurrent BIOS install
timed out in AHCI; a same-artifact repeat passes, but its trigger is not isolated
and stress reliability remains unqualified. [Public release/site closure](../../evidence/M12/2/publication-results.json)
passes: twenty public assets, 305 pages and 2,053 discovered links, with
current-source guides and desktop/mobile homepage verification. Full final M12 regression remains M12.18.

**Previous M12.1 / 0.12.1 passed its native and public stage qualification.**
[Install M12.1](../handbook/install-m121.md),
[release scope and checksums](../releases/m121-v0.12.1.md),
[exact-source acceptance](../../evidence/M12/1/acceptance-results.json).
All 568 compiled inputs match Git; QEMU SATA/UEFI and BIOS, the exact enabled-device
VMware starter, real 150%/4K, focus/scroll input, idle and twelve cached/full
comparisons pass. Native acceptance and
[public release/site closure](../../evidence/M12/1/publication-results.json)
pass separately: twenty public assets, 297 pages and 1,950 discovered links,
with current source/guide/download and desktop/mobile checks. M12 continues in
order; full final M12 regression remains M12.18.

**Engacer OS M11.6 / 0.11.6 is the previous final M11 delivery.**
[Exact-source acceptance](../../evidence/M11/6/acceptance-results.json) passes
**M11-FINAL-VM-v1**: 36 native report groups, including 14 enabled-device VMware
controller/starter profiles, match 562 compiled inputs and the frozen final media.
[Release/downloads and limits](../releases/m116-v0.11.6.md),
[eight-step VMware installation](../handbook/install-m116.md),
[qualification decisions](../architecture/qualification-m116.md).
Setup safety/recovery, Files, Start, windows, actual 4K, USB failures/quota and
original 7-Zip MSI/console lifecycle pass on these bytes. The exact ZIP's 106
application payload hashes and independent installed boots are verified.
Earlier M10 and M11 stage artifacts remain immutable. Public release, website
and exact-download readback are separate required publication records.

The new ISO and exact blank-disk VMware starter are branded Engacer OS.
The canonical public/MIT repository is
[enginsoysal/engacer-os](https://github.com/enginsoysal/engacer-os), independent
from BrixCanvas. The native English documentation site is
[engaceros.brixcanvas.com](https://engaceros.brixcanvas.com).
Current guides and official download articles update automatically from GitHub;
homepage editing and public release verification are separate required checks.
Historical Engine OS tags, binaries, evidence and internal ABI identities remain
unchanged. The previous releases below are historical qualification, not new media.

## Historical M12 development snapshots

The following records describe earlier M12 work, not the current development state. M12.0-M12.18 are complete within their recorded scopes. M14.2 is the current implementation stage.

**Historical snapshot: M12.0 through M12.3 closed; M12.4 windows and title bars in progress.**
[Design acceptance](../../evidence/M12/0/acceptance-results.json) and
[public delivery](../../evidence/M12/0/publication-results.json) include original
concepts, contrast, preserved baseline, exact design archives and fresh website
readback. Later native M12 stages provide separately qualified media. The owner authorized
[nineteen ordered stages, M12.0-M12.18](../milestones/m12.md). Each stage closes
its tests, English guides, GitHub delivery and fresh public website verification
before the next begins. [Design contract](../architecture/desktop-m12.md),
[source-backed inventory](../architecture/m12-inventory.md) and
[expected journeys](../handbook/desktop-m12.md). Concepts are explicitly labeled;
M12.0 provided no new native ISO. M12.6 had a separately scoped historical download;
M11.6's broader final matrix remains historical proof for its own frozen bytes.

### Completed M11 development sequence

[M11: familiar setup and desktop](../milestones/m11.md) proceeds strictly from
M11.0 through M11.6, with GitHub and public website verification between stages.
**M11.0 design is complete:** [interaction and visual contract](../architecture/desktop-m11.md),
four original concept screens, resource/safety bounds and the
[user-flow guide](../handbook/desktop-install-m11.md). These are design evidence.
**M11.1 native input is complete within its stage scope:** fourteen actual guest
tasks, production classifier checks, 535 source inputs and thirteen artifact
digests pass [the stage acceptance](../../evidence/M11/1/acceptance-results.json).
Selection/double-open, context/keyboard focus, Ctrl/Shift/marquee, release-outside,
drag threshold and the saved click interval include installed and detached startup.
[Implementation and decisions](../architecture/input-m11.md).
**M11.2 native Files is complete within its stage scope:**
[23 guest tasks, 288 storage fault cases and exact-source acceptance](../../evidence/M11/2/acceptance-results.json)
cover real file/subtree copy, move, rename, recycle/restore, guarded replacement,
Undo, shortcuts, associations, drag/drop, Properties and persistent views/sorting.
[Files guide](../handbook/files-m11.md) - [decisions](../architecture/files-m11.md).
The extra desktop fixed state is 410,444 bytes, below its 512-KiB budget.
**M11.3 Start and taskbar are complete within their native stage scope:**
[22 native tasks and production checks](../../evidence/M11/3/acceptance-results.json)
cover local search, editable categories/pins, taskbar order/alignment, real
window restoration, optional removal, input parity, quota, saved preferences
and actual virtual restart/S5. [Guide](../handbook/start-m11.md) -
[decisions and explicit power limits](../architecture/start-m11.md).
Fixed desktop BSS/data adds 12,256 bytes.
**M11.4 native windows and appearance are complete within their stage scope:**
[exact source/artifact evidence](../../evidence/M11/4/acceptance-results.json)
covers maximize/restore, all resize edges/corners, snapping/preview/cancel,
Alt+Tab, USB/PS2 shortcuts, dirty-close review, per-user appearance/normal geometry,
actual ordinary/150%/4K buffers and independent saved startup. The exact enabled-
device VMware SATA/UEFI starter installs, restarts with the ISO and boots without
it twice. Cached/full viewport pixels match in twelve comparisons. Added fixed
desktop state is 768 bytes; retained managed pages and idle paints stay unchanged.
[Guide](../handbook/windows-m11.md) - [decisions](../architecture/windows-m11.md).
Each remaining stage now includes a visible release and full public site/manual/
download update before proceeding. **M11.5 expanded setup is now complete within
its native stage scope:** [26 task groups](../../evidence/M11/5/acceptance-results.json)
cover retained choices, actual layouts/scaling, optional app selection and offline
reinstall/run/removal, reviewed partition/format/replacement, write-fault refusal,
retry after controller restart, visible UEFI recovery entry, real repair and
ordinary/150%/4K installed resets/two disk-only boots. The exact VMware starter
passes enabled-device SATA/UEFI installation and independent startup. Fixed
desktop state grows by sixteen bytes; app lifecycle retains no managed pages.
[Guide](../handbook/install-m115.md), [decisions](../architecture/setup-m115.md).
**M11.6 full final regression passes:**
[36 native report groups](../../evidence/M11/6/acceptance-results.json) include
all 14 VMware controller/starter profiles and the exact original-app lifecycle.
The final fixed desktop state remains 543,828 bytes, unchanged from M11.5 and
423,484 bytes above M11.1, below the 512-KiB growth budget. The 288 storage-fault
cases, zero retained-page checks, idle and 12 exact viewport comparisons pass.
[Resource evidence](../../evidence/M11/6/resources.json),
[final release](../releases/m116-v0.11.6.md). Later hardware and Windows expansion
remain separate work; physical devices, ARM and GPU 3D are not qualified here.

## Inherited hardware baseline and qualification limits

Common bounded device/capability reporting, Settings - Devices, saved US layouts,
working qualified keyboard/mouse/wheel/hubs/reconnect, guarded FAT32 USB file copies
and safe removal. New-artifact VMware controller installation/persistence/two
independent boots and the original 7-Zip MSI/console lifecycle pass. Native
ordinary/150%/4K movement, repaint, stable retained pages and halted idle CPUs have
separate proof. All normal tasks use the native graphical interface.

The standard VMware profile has 128 MiB and a new growable 20-GiB SATA disk.
64-MiB OVMF with boot-attached USB storage remains a recorded unqualified allocation
failure; its successful low-RAM journey connects USB after installed startup.
USB writes have bounded clean mirrored FAT32/BOT requirements. No universal
hardware, physical/ARM, vendor GPU 3D or general Windows compatibility is claimed.
See the release's exact limits; configured guest RAM is not memory consumption.

## Next hardware phases

3. Useful Ethernet/Wi-Fi configuration, downloads and reconnect.
4. Comprehensive speakers/headphones/microphone and audio device selection.
5. Qualified vendor GPU acceleration, APIs, display and power/error handling.
6. Original Windows Steam/game tasks with GPU, audio, input and persistent saves.
7. Laptops/docks/power, Bluetooth, other peripherals and separately qualified ARM.

The wider MS-DOS and Windows 1.x-11 program remains open; only the named original
7-Zip x64 console/MSI profile is qualified. Linux/macOS remain later execution
environments. Recognition is not usable hardware, and a launch is not a complete
application task. [Full hardware contract](../milestones/m10.md),
[Windows program](windows-compatibility.md).

## Historical milestone register

| Milestone | Status | Evidence/boundary |
|---|---|---|
| M10 hardware phases 1 and 2 | Complete within M10-DEVICES-VM-v1 | [27 exact-source/artifact gates](../../evidence/M10/acceptance-results.json), [release](../releases/m10-v0.10.0.md), [Devices/USB guide](../handbook/hardware-m10.md); later hardware phases remain open |
| M9.2 automatic writable storage | Historical complete within M92-STORAGE-VM-v1 | [Acceptance](../../evidence/M9.2/acceptance-results.json); its controller matrix is requalified on M10 |
| M0 architecture/toolchain | Complete | [51 technical checks](../../evidence/M0/README.md); no app compatibility claim |
| M1 own-kernel boot | Complete, virtual scope | [Historical evidence](../../evidence/M1/README.md); one VMware boot user-observed |
| M2 protected native processes | Complete within native-only, single-active-CPU scope | [Current M2 evidence](../../evidence/M2/README.md), [fresh acceptance](../../evidence/M2/acceptance-results.json) |
| M3 scheduling/general VM/concurrency | Complete within documented native VM scope | [Contracts and limits](../milestones/m3.md), [fresh acceptance](../../evidence/M3/acceptance-results.json); native execution on 1/2/4 CPUs, bounded threads/waits/COW/pressure |
| M4 persistent storage/input | Complete within documented native filesystem/virtual-device scope | [Fresh acceptance](../../evidence/M4/acceptance-results.json), [AHCI/ext2/VFS and USB/PS/2 contracts](../milestones/m4-contract.md) |
| M4.5 broader boot/hardware | Complete within M45-VM-v1 | [Fresh acceptance](../../evidence/M4.5/acceptance-results.json), [approved scope](../milestones/m4.5.md), [final ISO and VMware guide](../releases/m45-v0.4.5.md); dual BIOS/UEFI, ordinary storage, checked filesystems, driver status/input/hubs/UAS, faults/resource/SMP and 23 owner-trust checks; physical/factory trust and production key operations are separate unqualified follow-ups |
| M5 live/install/recovery | Complete within M5-VM-v1 | [Contract](../milestones/m5.md), [acceptance](../../evidence/M5/acceptance-results.json), [installation tutorial](../handbook/install.md); native installer, detached boot, bounded live/persistent volume and same-build repair |
| M6 real product installation | Complete within M6-VM-v1 | [Native wizard, storage and recovery](../milestones/m6.md), [exact acceptance](../../evidence/M6/acceptance-results.json), [VMware handbook](../handbook/install-m6.md) |
| M7.5 installer and installed restart | Qualified within M75-VM-v1 | [Nine exact-artifact gates](../../evidence/M7.5/acceptance-results.json), [novice guide](../handbook/install-m75.md); actual VMware BIOS/UEFI and retained/removed-ISO boots |
| M8 original Windows MSI/console | First app qualified within M8-MSI1-VM-v1; wider M8 in progress | [Exact evidence](../../evidence/M8/acceptance-results.json), [release](../releases/m8-v0.8.0.md); original 7-Zip x64 MSI, executable/DLL, archive tasks, removal and reinstall |
| M7.4 standard apps | First bounded delivery qualified within M74-VM-v1 | [Exact evidence](../../evidence/M7.4/acceptance-results.json), [all apps and limits](../handbook/apps-m74.md); 16 optional packages, source/data independence, real formats and audio |
| M7.3 native visual quality and HiDPI | Complete within M73-VM-v1 | [Current evidence](../../evidence/M7.3/acceptance-results.json), [VMware ZIP and ISO](../releases/m73-v0.7.3.md); measured typography, actual 4K, safe scaling and structured design review |
| M7.2 installation and folder desktop | Complete within M72-VM-v1 | [Historical evidence](../../evidence/M7.2/acceptance-results.json), [VMware starter and ISO](../releases/m72-v0.7.2.md); immediate real persistent desktop plus separately tested independent boot |
| M7.1 installer disk manager | Complete within M71-VM-v1 | [Exact acceptance](../../evidence/M7.1/acceptance-results.json); GPT/primary-MBR data operations, FAT32/Engine quick formats, explicit whole-disk replacement, equal-capacity disk isolation and detached desktop |
| M7 real desktop | Complete within M7-VM-v1 | [Exact acceptance](../../evidence/M7/acceptance-results.json), [delivery/limits](../milestones/m7.md), [VMware installation](../handbook/install-m7.md), [desktop controls](../handbook/desktop-m7.md); original DOS/Windows execution remains M8 |
| M5.1 guided UX/distributions | Complete within M51-VM-v1 | [Contract](../milestones/m5.1.md), [guided tutorial](../handbook/install-m51.md), [custom distributions](../handbook/distributions.md), [acceptance](../../evidence/M5.1/acceptance-results.json) |


Accepted historical reports and artifacts are immutable. Reproduce them only in
a separate checkout. Every new behavior updates English design, user instructions,
tests/evidence and GitHub together. No splash screen, stub or host-only probe
qualifies a runtime milestone.

Historical M14.7 development observations are retained in `evidence/M14/7/development/wix-threads-native-351`; they precede the accepted M14.7 installation, persistence and recovery qualification linked above.
