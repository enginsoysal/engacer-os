/* Explicit fail-at-call diagnostics for known static imports of the pinned GUI.
 * These are NOT working APIs and never establish application qualification.
 * Optional GetProcAddress discovery hides these addresses so fallbacks still work. */
static NORETURN void MS ui_guard144_3(void){fail8("Not implemented: comctl32.dll!#17");}
static NORETURN void MS ui_guard144_4(void){fail8("Not implemented: comctl32.dll!PropertySheetW");}
static NORETURN void MS ui_guard144_9(void){fail8("Not implemented: ole32.dll!ReleaseStgMedium");}
static NORETURN void MS ui_guard144_16(void){fail8("Not implemented: ole32.dll!DoDragDrop");}
static NORETURN void MS ui_guard144_40(void){fail8("Not implemented: user32.dll!ChildWindowFromPointEx");}
static NORETURN void MS ui_guard144_41(void){fail8("Not implemented: user32.dll!WindowFromPoint");}
static NORETURN void MS ui_guard144_52(void){fail8("Not implemented: user32.dll!CheckMenuRadioItem");}
static NORETURN void MS ui_guard144_56(void){fail8("Not implemented: user32.dll!CheckRadioButton");}
static NORETURN void MS ui_guard144_69(void){fail8("Not implemented: user32.dll!TrackPopupMenuEx");}
static NORETURN void MS ui_guard144_89(void){fail8("Not implemented: advapi32.dll!RegDeleteKeyExW");}
static NORETURN void MS ui_guard144_91(void){fail8("Not implemented: shell32.dll!ExtractIconExW");}
static NORETURN void MS ui_guard144_92(void){fail8("Not implemented: shell32.dll!SHGetDesktopFolder");}
static NORETURN void MS ui_guard144_98(void){fail8("Not implemented: shell32.dll!ShellExecuteExW");}
static NORETURN void MS ui_guard144_99(void){fail8("Not implemented: shell32.dll!ShellExecuteW");}
static NORETURN void MS ui_guard144_100(void){fail8("Not implemented: shell32.dll!SHGetPathFromIDListW");}
static NORETURN void MS ui_guard144_101(void){fail8("Not implemented: shell32.dll!SHBrowseForFolderW");}
static NORETURN void MS ui_guard144_105(void){fail8("Not implemented: kernel32.dll!SetPriorityClass");}
static NORETURN void MS ui_guard144_112(void){fail8("Not implemented: kernel32.dll!CopyFileExW");}
static NORETURN void MS ui_guard144_113(void){fail8("Not implemented: kernel32.dll!GetCompressedFileSizeW");}
static NORETURN void MS ui_guard144_114(void){fail8("Not implemented: kernel32.dll!FindNextChangeNotification");}
static NORETURN void MS ui_guard144_121(void){fail8("Not implemented: kernel32.dll!FindCloseChangeNotification");}
static NORETURN void MS ui_guard144_129(void){fail8("Not implemented: kernel32.dll!GetVolumeInformationW");}
static void raise_text148(uint64_t pointer){for(unsigned i=0;i<256;++i){if(pointer>UINT64_MAX-i||sys8(W8_SYS_ACCESS,pointer+i,1,1,0,0)){print8("<unreadable>");return;}char value[2]={*(char*)(uintptr_t)(pointer+i),0};if(!value[0])return;if((uint8_t)value[0]<32||(uint8_t)value[0]>126){print8("?");}else print8(value);}print8("<bounded>");}
#ifndef ENGINE_M14
static NORETURN void MS ui_guard144_133(void){fail8("Not implemented: kernel32.dll!RtlVirtualUnwind");}
static NORETURN void MS ui_guard144_134(void){fail8("Not implemented: kernel32.dll!RtlLookupFunctionEntry");}
#endif
static NORETURN void MS ui_guard144_136(void){fail8("Not implemented: mpr.dll!WNetEnumResourceW");}
static NORETURN void MS ui_guard144_137(void){fail8("Not implemented: mpr.dll!WNetAddConnection2W");}
static NORETURN void MS ui_guard144_138(void){fail8("Not implemented: mpr.dll!WNetOpenEnumW");}
static NORETURN void MS ui_guard144_139(void){fail8("Not implemented: mpr.dll!WNetGetResourceParentW");}
static NORETURN void MS ui_guard144_140(void){fail8("Not implemented: mpr.dll!WNetGetResourceInformationW");}
static NORETURN void MS ui_guard144_141(void){fail8("Not implemented: mpr.dll!WNetCloseEnum");}
/* Known helper import: diagnostic only, hidden from optional API discovery. */
#ifndef ENGINE_M14
static NORETURN void MS ui_guard144_109(void){fail8("Not implemented: kernel32.dll!CreateToolhelp32Snapshot");}
static NORETURN void MS ui_guard144_128(void){fail8("Not implemented: kernel32.dll!GetDriveTypeW");}
static NORETURN void MS ui_guard144_122(void){fail8("Not implemented: kernel32.dll!GetWindowsDirectoryW");}
static NORETURN void MS ui_guard144_108(void){fail8("Not implemented: kernel32.dll!Process32FirstW");}
static NORETURN void MS ui_guard144_107(void){fail8("Not implemented: kernel32.dll!Process32NextW");}
static NORETURN void MS ui_guard144_131(unsigned code,unsigned flags,unsigned count,const uint64_t*arguments){
 print8("Unsupported software exception code=");number8(code);print8(" flags=");number8(flags);print8(" parameters=");number8(count);print8("\n");
 /* Delay-load diagnostics only. Never swallow the original exception or
  * turn a missing original DLL/function into a successful load. */
 if((code==0xc06d007eu||code==0xc06d007fu)&&count==1&&arguments&&!sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)arguments,8,1,0,0)){
  uint64_t info=arguments[0];if(!sys8(W8_SYS_ACCESS,info,72,1,0,0)&&*(uint32_t*)(uintptr_t)info==72){
   print8("Original delay-load DLL: ");raise_text148(*(uint64_t*)(uintptr_t)(info+24));print8(" symbol: ");
   if(*(uint32_t*)(uintptr_t)(info+32))raise_text148(*(uint64_t*)(uintptr_t)(info+40));else number8(*(uint32_t*)(uintptr_t)(info+40));
   print8(" error=");number8(*(uint32_t*)(uintptr_t)(info+64));print8("\n");
  }
 }
 fail8("Not implemented: kernel32.dll!RaiseException");
}
static NORETURN void MS ui_guard144_135(void){fail8("Not implemented: kernel32.dll!RtlCaptureContext");}
static NORETURN void MS ui_guard146_font(void){fail8("Not implemented: gdi32.dll!CreateFontIndirectW");}
static NORETURN void MS ui_guard144_97(void){fail8("Not implemented: shell32.dll!SHChangeNotify");}
static NORETURN void MS ui_guard144_96(void){fail8("Not implemented: shell32.dll!SHFileOperationW");}
#endif
typedef struct {unsigned provider,ordinal;const char*name;void*address;} guard_export144;
static const guard_export144 guards144[]={
#ifndef ENGINE_M14
{1,0,"CreateToolhelp32Snapshot",ui_guard144_109},
{1,0,"GetDriveTypeW",ui_guard144_128},
{1,0,"GetWindowsDirectoryW",ui_guard144_122},
{1,0,"Process32FirstW",ui_guard144_108},
{1,0,"Process32NextW",ui_guard144_107},
{1,0,"RaiseException",ui_guard144_131},
{1,0,"RtlCaptureContext",ui_guard144_135},
{8,0,"CreateFontIndirectW",ui_guard146_font},
{10,0,"SHChangeNotify",ui_guard144_97},
{10,0,"SHFileOperationW",ui_guard144_96},
#endif
{6,17,0,ui_guard144_3},
{6,0,"PropertySheetW",ui_guard144_4},
{9,0,"ReleaseStgMedium",ui_guard144_9},
{9,0,"DoDragDrop",ui_guard144_16},
{4,0,"ChildWindowFromPointEx",ui_guard144_40},
{4,0,"WindowFromPoint",ui_guard144_41},
{4,0,"CheckMenuRadioItem",ui_guard144_52},
{4,0,"CheckRadioButton",ui_guard144_56},
{4,0,"TrackPopupMenuEx",ui_guard144_69},
{5,0,"RegDeleteKeyExW",ui_guard144_89},
{10,0,"ExtractIconExW",ui_guard144_91},
{10,0,"SHGetDesktopFolder",ui_guard144_92},
{10,0,"ShellExecuteExW",ui_guard144_98},
{10,0,"ShellExecuteW",ui_guard144_99},
{10,0,"SHGetPathFromIDListW",ui_guard144_100},
{10,0,"SHBrowseForFolderW",ui_guard144_101},
{1,0,"SetPriorityClass",ui_guard144_105},
{1,0,"CopyFileExW",ui_guard144_112},
{1,0,"GetCompressedFileSizeW",ui_guard144_113},
{1,0,"FindNextChangeNotification",ui_guard144_114},
{1,0,"FindCloseChangeNotification",ui_guard144_121},
{1,0,"GetVolumeInformationW",ui_guard144_129},
#ifndef ENGINE_M14
{1,0,"RtlVirtualUnwind",ui_guard144_133},
{1,0,"RtlLookupFunctionEntry",ui_guard144_134},
#endif
{11,0,"WNetEnumResourceW",ui_guard144_136},
{11,0,"WNetAddConnection2W",ui_guard144_137},
{11,0,"WNetOpenEnumW",ui_guard144_138},
{11,0,"WNetGetResourceParentW",ui_guard144_139},
{11,0,"WNetGetResourceInformationW",ui_guard144_140},
{11,0,"WNetCloseEnum",ui_guard144_141},
};
static void*guard_lookup144(unsigned provider,const char*name,unsigned ordinal){for(unsigned i=0;i<sizeof(guards144)/sizeof(guards144[0]);++i){const guard_export144*g=guards144+i;if(g->provider==provider&&((name&&g->name&&equal8(name,g->name))||(!name&&!g->name&&g->ordinal==ordinal)))return g->address;}return 0;}
static unsigned guard_address144(void*address){for(unsigned i=0;i<sizeof(guards144)/sizeof(guards144[0]);++i)if(guards144[i].address==address)return 1;return 0;}
