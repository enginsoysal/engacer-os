"""Build the freestanding i386 user-mode controls image and its export index."""
from pathlib import Path
import struct
from m1 import ROOT, command, pinned_tools

def prepare(directory,tools):
    directory=Path(directory).resolve()
    obj=directory/'controls36.o'
    image=directory/'controls36.bin'
    command([tools['clang'],'--target=i386-unknown-none-elf','-Os','-std=c17','-ffreestanding',
             '-fno-builtin','-fno-pic','-fno-pie','-mno-sse','-mstack-alignment=4',
             '-fno-stack-protector','-fno-asynchronous-unwind-tables','-Iinclude',
             '-Wall','-Wextra','-Werror','-c','user/windows8/controls36.c','-o',obj])
    command([tools['ld.lld'],'-m','elf_i386','--oformat=binary','-T','user/windows8/controls36.ld',obj,'-o',image])
    payload=image.read_bytes()
    base=0x40100000
    names=('InitCommonControls','InitCommonControlsEx','GetClassInfoW','CreateWindowExW','SendMessageW','DestroyWindow',
           'GetDC','ReleaseDC','CreateBitmap','DeleteObject','ImageList_Create','ImageList_Destroy',
           'ImageList_GetImageCount','ImageList_GetIconSize','ImageList_AddMasked','ImageList_Draw',
           'GetClientRect','GetWindowRect','ClientToScreen','ScreenToClient','IsWindow','IsWindowVisible',
           'IsWindowEnabled','EnableWindow','SetWindowTextW','GetWindowTextW','GetWindowTextLengthW',
           'BeginPaint','EndPaint','InvalidateRect','ValidateRect','GetUpdateRect','FillRect','GetSysColor',
           'CreateSolidBrush','CreateBrushIndirect',
           'DrawTextW','GetTextExtentPoint32W','TextOutW','SetTextColor','SetBkColor','SetBkMode',
           'PostMessageW','PeekMessageW','DispatchMessageW','PostQuitMessage','GetMessageW','GetMessagePos',
           'wsprintfA','wsprintfW','CharNextA','CharNextW','CharPrevW','MessageBoxIndirectW','MessageBoxW',
           'GetDlgItemTextW','SetDlgItemTextW','GetDlgItem','CheckDlgButton','IsDlgButtonChecked','SendDlgItemMessageW',
           'GetSystemMetrics','SystemParametersInfoW','GetDeviceCaps',
           'CreatePopupMenu','IsMenu','AppendMenuW','GetMenuItemCount','GetMenuItemID','EnableMenuItem','DestroyMenu','TrackPopupMenu',
           'GlobalAlloc','GlobalFree','GlobalLock','GlobalUnlock','GlobalSize','GlobalFlags','GlobalHandle',
           'OpenClipboard','CloseClipboard','EmptyClipboard','SetClipboardData','GetClipboardData',
           'IsClipboardFormatAvailable','CountClipboardFormats','EnumClipboardFormats',
           'GetClipboardOwner','GetOpenClipboardWindow','GetClipboardSequenceNumber',
           'CallWindowProcW','DefWindowProcW','GetWindowLongW','SetWindowLongW','LoadCursorW','SetCursor',
           'SetWindowPos','ShowWindow',
           'RegisterClassW','UnregisterClassW','GetClassLongW','SetClassLongW','GetSystemMenu','SetForegroundWindow',
           'EndDialog','CreateDialogParamW','DialogBoxParamW',
           'ExitWindowsEx','SetTimer','KillTimer',
           'SendMessageTimeoutW','FindWindowExW',
           'LoadImageW','DrawIconEx','DestroyIcon',
           'CreateFontIndirectW','SelectObject','GetCurrentObject',
           'lstrcpyA','lstrcpynW','lstrcmpiA','lstrcmpiW','GetTempFileNameW',
           'SetEnvironmentVariableW','GetEnvironmentVariableW','ExpandEnvironmentStringsW',
           'GetShortPathNameW','SearchPathW',
           'WritePrivateProfileStringW','GetPrivateProfileStringW','StringFromGUID2','CLSIDFromString','IsProcessorFeaturePresent','GetPrivateProfileIntW','LoadStringW','GetClassNameW','GetWindowThreadProcessId','GetLastActivePopup','TranslateMessage',
           'OpenSCManagerW','OpenServiceW','QueryServiceStatus','CloseServiceHandle','IsDialogMessageW','GetFocus','SetFocus','MsgWaitForMultipleObjects','WaitForInputIdle',
           'SetWindowsHookExW','UnhookWindowsHookEx','CallNextHookEx',
           'AllocateAndInitializeSid','IsValidSid','GetLengthSid','EqualSid','CopySid','ConvertSidToStringSidW','ConvertStringSidToSidW','GetSidIdentifierAuthority','GetSidSubAuthorityCount','GetSidSubAuthority','FreeSid',
           'GetFileVersionInfoSizeW','GetFileVersionInfoW','VerQueryValueW')
    offsets=struct.unpack_from('<%dI'%len(names),payload)
    if not all(base+4*len(names)<=a<base+len(payload) for a in offsets) or len(payload)>0x40000:
        raise ValueError('bad control exports or image size')
    lines=[f'#define CONTROLS_BASE36 0x{base:x}u','#define CONTROLS_STATE36 0x40140000u',
           '#define CONTROLS_DATA36 0x10000u','static const uint8_t controls_image36[]={']
    for i in range(0,len(payload),24):
        lines.append(','.join(map(str,payload[i:i+24]))+',')
    lines+=['};','static const struct {const char *library,*name;uint32_t address;} controls_exports36[]={']
    for name,address in zip(names,offsets):
        library=('version' if name in ('GetFileVersionInfoSizeW','GetFileVersionInfoW','VerQueryValueW') else
                 'advapi32'  if name in ('OpenSCManagerW','OpenServiceW','QueryServiceStatus','CloseServiceHandle',
                                          'AllocateAndInitializeSid','IsValidSid','GetLengthSid','EqualSid','CopySid','ConvertSidToStringSidW','ConvertStringSidToSidW','GetSidIdentifierAuthority','GetSidSubAuthorityCount','GetSidSubAuthority','FreeSid') else
                 'ole32' if name in ('StringFromGUID2','CLSIDFromString') else
                 'kernel32' if name.startswith(('Global','lstr','GetTempFileNameW','SetEnvironment','GetEnvironment','ExpandEnvironment','GetShortPathNameW','SearchPathW','WritePrivateProfile','GetPrivateProfile','IsProcessorFeaturePresent')) else
                 'comctl32' if name.startswith(('InitCommonControls','ImageList_')) else
                 'gdi32' if name in ('CreateFontIndirectW','SelectObject','GetCurrentObject','CreateBitmap','DeleteObject','CreateSolidBrush','CreateBrushIndirect',
                 'GetTextExtentPoint32W','TextOutW','SetTextColor','SetBkColor','SetBkMode','GetDeviceCaps') else 'user32')
        lines.append(' {"%s.dll","%s",%#xu},'%(library,name,address))
    (directory/'controls36.h').write_bytes(('\n'.join(lines+['};',''])).encode('ascii'))
