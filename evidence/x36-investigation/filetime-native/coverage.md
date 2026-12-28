# Nested installer binding inventory

Static names only. x64 lines refer to API8 registrations in user/windows8/api.c at 83bdec1e. These are candidates for reuse. Availability, calling convention and behaviour require separate runtime tests. The table covers the 144 unresolved direct imports at d513194f.

| DLL | Symbol | x64 line | i386 status |
|---|---|---:|---|
| ADVAPI32.dll | AdjustTokenPrivileges | 2982 | unresolved |
| ADVAPI32.dll | LookupPrivilegeValueW | 2982 | unresolved |
| ADVAPI32.dll | OpenProcessToken | 2982 | unresolved |
| ADVAPI32.dll | RegDeleteKeyW | 2982 | unresolved |
| ADVAPI32.dll | RegDeleteValueW | 2982 | unresolved |
| ADVAPI32.dll | RegEnumKeyW | — | unresolved |
| ADVAPI32.dll | RegEnumValueW | 2982 | unresolved |
| ADVAPI32.dll | SetFileSecurityW | 2982 | unresolved |
| COMCTL32.dll | #17 | — | unresolved |
| COMCTL32.dll | ImageList_AddMasked | 2943 | unresolved |
| COMCTL32.dll | ImageList_Create | 2943 | unresolved |
| COMCTL32.dll | ImageList_Destroy | 2943 | unresolved |
| GDI32.dll | CreateBrushIndirect | — | unresolved |
| GDI32.dll | CreateFontIndirectW | 2771 | unresolved |
| GDI32.dll | DeleteObject | 2943 | unresolved |
| GDI32.dll | GetDeviceCaps | 2770 | unresolved |
| GDI32.dll | SelectObject | 2771 | unresolved |
| GDI32.dll | SetBkColor | 2981 | unresolved |
| GDI32.dll | SetBkMode | 2981 | unresolved |
| GDI32.dll | SetTextColor | 2981 | unresolved |
| KERNEL32.dll | CompareFileTime | 2977 | bound at f9dfa273 |
| KERNEL32.dll | CopyFileW | 2783 | unresolved |
| KERNEL32.dll | CreateDirectoryW | 2973 | bound by 84a1cf78 |
| KERNEL32.dll | DeleteFileW | 2973 | bound by 84a1cf78 |
| KERNEL32.dll | ExpandEnvironmentStringsW | 2972 | unresolved |
| KERNEL32.dll | FindClose | 2973 | unresolved |
| KERNEL32.dll | FindFirstFileW | 2973 | unresolved |
| KERNEL32.dll | FindNextFileW | 2973 | unresolved |
| KERNEL32.dll | GetCurrentProcess | 2972 | bound by 84a1cf78 |
| KERNEL32.dll | GetDiskFreeSpaceW | 2973 | unresolved |
| KERNEL32.dll | GetFileAttributesW | 2973 | bound by 84a1cf78 |
| KERNEL32.dll | GetFileSize | 2973 | bound by 84a1cf78 |
| KERNEL32.dll | GetFullPathNameW | 2973 | unresolved |
| KERNEL32.dll | GetModuleFileNameW | 2977 | unresolved |
| KERNEL32.dll | GetModuleHandleA | 2977 | unresolved |
| KERNEL32.dll | GetModuleHandleW | 2977 | unresolved |
| KERNEL32.dll | GetPrivateProfileStringW | — | unresolved |
| KERNEL32.dll | GetShortPathNameW | 2764 | unresolved |
| KERNEL32.dll | GetSystemDirectoryW | 2787 | bound by 84a1cf78 |
| KERNEL32.dll | GetTempFileNameW | 2973 | unresolved |
| KERNEL32.dll | GetVersion | 2972 | bound by 84a1cf78 |
| KERNEL32.dll | GetWindowsDirectoryW | 2787 | bound by 84a1cf78 |
| KERNEL32.dll | GlobalAlloc | 2739 | unresolved |
| KERNEL32.dll | GlobalFree | 2739 | unresolved |
| KERNEL32.dll | GlobalLock | 2739 | unresolved |
| KERNEL32.dll | GlobalUnlock | 2739 | unresolved |
| KERNEL32.dll | LoadLibraryExW | 2977 | unresolved |
| KERNEL32.dll | MoveFileExW | 2973 | bound by 84a1cf78 |
| KERNEL32.dll | MoveFileW | 2973 | bound by 84a1cf78 |
| KERNEL32.dll | MulDiv | 2772 | bound by 84a1cf78 |
| KERNEL32.dll | MultiByteToWideChar | 2977 | bound at f9dfa273 |
| KERNEL32.dll | RemoveDirectoryW | 2973 | bound by 84a1cf78 |
| KERNEL32.dll | SearchPathW | 2914 | unresolved |
| KERNEL32.dll | SetCurrentDirectoryW | 2973 | unresolved |
| KERNEL32.dll | SetEnvironmentVariableW | 2972 | unresolved |
| KERNEL32.dll | SetErrorMode | 2919 | unresolved |
| KERNEL32.dll | SetFileAttributesW | 2973 | bound by 84a1cf78 |
| KERNEL32.dll | SetFileTime | 2973 | bound at 83bdec1e |
| KERNEL32.dll | Sleep | 2977 | unresolved |
| KERNEL32.dll | WideCharToMultiByte | 2977 | bound at f9dfa273 |
| KERNEL32.dll | WritePrivateProfileStringW | — | unresolved |
| KERNEL32.dll | lstrcatW | 2942 | bound at f9dfa273 |
| KERNEL32.dll | lstrcmpW | 2731 | bound at f9dfa273 |
| KERNEL32.dll | lstrcmpiA | — | unresolved |
| KERNEL32.dll | lstrcmpiW | — | unresolved |
| KERNEL32.dll | lstrcpyA | — | unresolved |
| KERNEL32.dll | lstrcpynW | — | unresolved |
| KERNEL32.dll | lstrlenA | 2942 | bound by 84a1cf78 |
| KERNEL32.dll | lstrlenW | 2942 | bound by 84a1cf78 |
| SHELL32.dll | SHBrowseForFolderW | — | unresolved |
| SHELL32.dll | SHFileOperationW | 2921 | unresolved |
| SHELL32.dll | SHGetFileInfoW | 2980 | unresolved |
| SHELL32.dll | SHGetPathFromIDListW | — | unresolved |
| SHELL32.dll | SHGetSpecialFolderLocation | 2980 | unresolved |
| SHELL32.dll | ShellExecuteExW | — | unresolved |
| USER32.dll | AppendMenuW | 2979 | unresolved |
| USER32.dll | BeginPaint | 2981 | unresolved |
| USER32.dll | CallWindowProcW | 2945 | unresolved |
| USER32.dll | CharNextA | — | unresolved |
| USER32.dll | CharNextW | — | unresolved |
| USER32.dll | CharPrevW | — | unresolved |
| USER32.dll | CheckDlgButton | 2743 | unresolved |
| USER32.dll | CloseClipboard | 2738 | unresolved |
| USER32.dll | CreateDialogParamW | 2744 | unresolved |
| USER32.dll | CreatePopupMenu | 2979 | unresolved |
| USER32.dll | CreateWindowExW | 2945 | unresolved |
| USER32.dll | DefWindowProcW | 2945 | unresolved |
| USER32.dll | DestroyWindow | 2945 | unresolved |
| USER32.dll | DialogBoxParamW | 2743 | unresolved |
| USER32.dll | DispatchMessageW | 2945 | unresolved |
| USER32.dll | DrawTextW | 2784 | unresolved |
| USER32.dll | EmptyClipboard | 2738 | unresolved |
| USER32.dll | EnableMenuItem | 2979 | unresolved |
| USER32.dll | EnableWindow | 2756 | unresolved |
| USER32.dll | EndDialog | 2743 | unresolved |
| USER32.dll | EndPaint | 2981 | unresolved |
| USER32.dll | ExitWindowsEx | 2744 | unresolved |
| USER32.dll | FillRect | 2981 | unresolved |
| USER32.dll | FindWindowExW | — | unresolved |
| USER32.dll | GetClassInfoW | 2945 | unresolved |
| USER32.dll | GetClientRect | 2756 | unresolved |
| USER32.dll | GetDC | 2981 | unresolved |
| USER32.dll | GetDlgItem | 2756 | unresolved |
| USER32.dll | GetDlgItemTextW | 2743 | unresolved |
| USER32.dll | GetMessagePos | — | unresolved |
| USER32.dll | GetSysColor | 2981 | unresolved |
| USER32.dll | GetSystemMenu | — | unresolved |
| USER32.dll | GetSystemMetrics | 2770 | unresolved |
| USER32.dll | GetWindowLongW | 2773 | unresolved |
| USER32.dll | GetWindowRect | 2756 | unresolved |
| USER32.dll | InvalidateRect | 2981 | unresolved |
| USER32.dll | IsWindow | 2945 | unresolved |
| USER32.dll | IsWindowEnabled | 2756 | unresolved |
| USER32.dll | IsWindowVisible | — | unresolved |
| USER32.dll | LoadCursorW | 2756 | unresolved |
| USER32.dll | LoadImageW | 2943 | unresolved |
| USER32.dll | MessageBoxIndirectW | — | unresolved |
| USER32.dll | OpenClipboard | 2738 | unresolved |
| USER32.dll | PeekMessageW | 2945 | unresolved |
| USER32.dll | PostQuitMessage | 2945 | unresolved |
| USER32.dll | RegisterClassW | 2945 | unresolved |
| USER32.dll | ReleaseDC | 2981 | unresolved |
| USER32.dll | ScreenToClient | 2756 | unresolved |
| USER32.dll | SendMessageTimeoutW | — | unresolved |
| USER32.dll | SendMessageW | 2945 | unresolved |
| USER32.dll | SetClassLongW | — | unresolved |
| USER32.dll | SetClipboardData | 2738 | unresolved |
| USER32.dll | SetCursor | 2756 | unresolved |
| USER32.dll | SetDlgItemTextW | 2756 | unresolved |
| USER32.dll | SetForegroundWindow | 2783 | unresolved |
| USER32.dll | SetTimer | 2980 | unresolved |
| USER32.dll | SetWindowLongW | — | unresolved |
| USER32.dll | SetWindowPos | 2782 | unresolved |
| USER32.dll | SetWindowTextW | 2945 | unresolved |
| USER32.dll | ShowWindow | 2945 | unresolved |
| USER32.dll | SystemParametersInfoW | 2756 | unresolved |
| USER32.dll | TrackPopupMenu | — | unresolved |
| USER32.dll | wsprintfA | — | unresolved |
| USER32.dll | wsprintfW | — | unresolved |
| ole32.dll | CoCreateInstance | 2735 | unresolved |
| ole32.dll | CoTaskMemFree | 2942 | unresolved |
| ole32.dll | IIDFromString | — | unresolved |
| ole32.dll | OleInitialize | 2755 | unresolved |
| ole32.dll | OleUninitialize | 2755 | unresolved |
