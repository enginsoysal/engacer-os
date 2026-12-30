/* i386 imports point at per-process stdcall and cdecl adapters. The adapter page is
 * immutable in ring 3 and carries no readable kernel pointers. */
#define PE32_THUNKS1410 ((uint32_t)W8_X86_BASE)
#define PE32_STACK1410 UINT32_C(0x5ff00000)
#define PE32_TEB1410 UINT32_C(0x5fe00000)
#define PE32_PEB36 (PE32_TEB1410+4096u)
#include <engine/winshared36.h>
/* Version and platform fields of the process environment block. Build is a
 * USHORT followed by the zero service-pack level in both guest ABIs. */
static int peb_version36(uint64_t location){
 uint32_t version[4]={windows_major148,windows_minor148,windows_build148,windows_platform148};
 return user8(location,version,sizeof(version),1)!=0;
}
#define PE32_STACK_BYTES1410 UINT32_C(0x10000)
#define COMMAND_A26 UINT32_C(0x5fc00000)
/* The command page is private. Keep the two 32-bit CRT globals
 * outside the command text and use the same addresses for direct imports
 * and the i386 pointer accessors. */
#define PE32_COMMODE36 (COMMAND_A26+4068u)
#define PE32_FMODE36 (COMMAND_A26+4072u)
#define PE32_FDIV36 (COMMAND_A26+4076u)

/* i386 CRT data, private to each image. Measure the Pentium division
 * residual in extended precision without changing the caller's FP state. */
static __attribute__((noinline)) uint32_t pe32_fdiv36(void){
 _Alignas(16) uint8_t saved[512];
 const int32_t n=4195835,d=3145727;
 int32_t residual;
 __asm__ volatile("fxsave64 %0; fninit; fildl %2; fidivl %3; fimull %3; "
                  "fisubl %2; fistpl %1; fxrstor64 %0"
                  :"=&m"(saved),"=m"(residual):"m"(n),"m"(d):"memory");
 return residual!=0;
}
#define ARGS_PAGE36 UINT32_C(0x5fa00000)
#define PE32_CRT_COMMAND36 (COMMAND_A26+4096u-8u)
#define PE32_COMMAND1410 (PE32_TEB1410+0x400u)
#define PE32_EXCEPTION_RETURN1410 UINT32_C(0x40000fe0)
#define PE32_EXCEPTION_RESUME1410 UINT32_C(0x141000ff)
#define PE32_DLL_RETURN25 UINT32_C(0x40000fb0)
#define X86_RESUME25 UINT32_C(0x141000fe)
#define PE32_THREAD_RETURN24 UINT32_C(0x40000fc0)
#define PE32_EXIT_RETURN1410 UINT32_C(0x40000ff0)
#define PE32_SEH36 UINT32_C(0x40001000)
#define PE32_GATE_FIRST1410 UINT32_C(0x14100000)

enum {
 X86_EXIT1410,X86_GET_ERROR1410,X86_SET_ERROR1410,X86_PID1410,
 X86_STD_HANDLE1410,X86_WRITE1410,X86_CREATE_FILE1410,X86_READ1410,
 X86_CLOSE_HANDLE1410,X86_COMMAND1410,
 X86_REG_OPEN1410,X86_REG_CREATE1410,X86_REG_QUERY1410,X86_REG_SET1410,X86_REG_CLOSE1410,X86_FILTER1410,X86_ALLOC22,X86_FREE22,
 X86_THREAD24,X86_EXIT_THREAD24,X86_TID24,X86_STATUS24,X86_WAIT24,X86_EVENT24,
 X86_SET24,X86_RESET24,X86_TLS_ALLOC24,X86_TLS_GET24,X86_TLS_SET24,X86_TLS_FREE24,X86_TICKS24,X86_LOAD25,X86_PROC25,X86_FREE25,
 X86_CREATE_A26,X86_COMMAND_A26,X86_ENV26,X86_SEEK26,X86_TIME26,X86_MEMORY26,
 X86_CREATE_PROCESS27,X86_EXIT_CODE27,X86_DIRECTORY27,
 X86_PIPE28,X86_GET_FLAGS28,X86_SET_FLAGS28,X86_TEMP32,X86_LOAD_A36,X86_PROTECT36,X86_MALLOC36,X86_CFREE36,
 X86_SCALE36,X86_VERSION36,X86_FILESIZE36,X86_LENA36,X86_LENW36,X86_SYSW36,X86_WINW36,X86_SYSWINW36,X86_SYSA36,X86_WINA36,X86_SYSWINA36,
 X86_MKDIR36,X86_RMDIR36,X86_DELETE36,X86_GETATTR36,X86_SETATTR36,X86_MOVE36,X86_MOVEEX36,X86_SELF36,
 X86_MB36,X86_WC36,X86_STRCPY36,X86_STRCAT36,X86_STRCMP36,X86_CMPTIME36,X86_GETTIME36,X86_SETTIME36,
 X86_CS_INIT36,X86_CS_SPIN36,X86_CS_EX36,X86_CS_ENTER36,X86_CS_TRY36,X86_CS_LEAVE36,X86_CS_DELETE36,
 X86_FILE_ANSI36,X86_SET_ANSI36,X86_SET_OEM36,X86_GET_ACP36,X86_GET_OEM36,
 X86_MODNAME_W36,X86_MODNAME_A36,X86_LOCAL_ALLOC36,X86_LOCAL_FREE36,X86_FORMAT_W36,X86_FORMAT_A36,X86_GETATTR_A36,X86_SETATTR_A36,
 X86_MKDIR_A36,X86_RMDIR_A36,X86_DELETE_A36,X86_MOVE_A36,X86_MOVEEX_A36,X86_MODULE_W36,X86_MODULE_A36,
 X86_SETDIR_W36,X86_SETDIR_A36,X86_GETDIR_A36,X86_TEMP_A36,
 X86_FIND_A36,X86_FIND_W36,X86_NEXT_A36,X86_NEXT_W36,X86_FIND_CLOSE36,X86_EOF36,X86_AFFINITY36,X86_INFO36,X86_NATIVE_INFO36,X86_FILE_INFO36,X86_WAIT_MANY36,X86_SLEEP36,X86_VERSION_A36,X86_VERSION_W36,X86_EVENT_A36,X86_PROCESS_A36,
 X86_SECTION_A36,X86_SECTION_W36,X86_VIEW36,X86_UNVIEW36,X86_RAISE36,
 X86_EXCHANGE36,X86_COMPAREEXCHANGE36,X86_EXCHANGEADD36,X86_INCREMENT36,X86_DECREMENT36,X86_START_A36,X86_START_W36,
 X86_COPY36,X86_MEMMOVE36,X86_FILL36,X86_COMPARE36,X86_THROW36,
 X86_STRLEN36,X86_CRT_STRCMP36,X86_STRNCMP36,X86_STRCHR36,X86_STRRCHR36,X86_STRSTR36,
 X86_CRT_WCSLEN36,X86_CRT_WCSCMP36,X86_CRT_WCSSTR36,X86_CRT_BEGIN36,X86_CRT_END36,
 X86_CRT_STRCPY36,X86_CRT_STRNCPY36,X86_CRT_STRCAT36,X86_CRT_WCSCPY36,X86_CRT_WCSNCPY36,X86_CRT_WCSCAT36,
 X86_CRT_TERMINATE36,X86_CRT_ABORT36,X86_CRT_EXIT36,X86_TYPE_DTOR36,X86_SIGNAL36,X86_XCPT36,X86_ONEXIT36,X86_CEXIT36,X86_NORMAL_EXIT36,X86_MAINARGS36,X86_ENV_PTR36,X86_COMMODE36,X86_FMODE36,X86_APP_TYPE36,X86_ERROR_MODE36,X86_AMSG36,X86_CONTROLFP36,X86_PURE36,X86_FIRST_STREAM36,X86_NEXT_STREAM36,X86_DEFAULT_DIRS36,X86_DLL_DIR36,X86_MEMORY_EX36,X86_BSTR36,X86_BSTR_LEN36,X86_BSTR_BYTES36,X86_BSTR_FREE36,X86_BSTR_SIZE36,X86_BSTR_BSIZE36,X86_VINIT36,X86_VCLEAR36,X86_VCOPY36,
 X86_ENUMKEY36,X86_ENUMVALUE36,X86_DELKEY36,X86_DELVALUE36,
 X86_OPEN_TOKEN36,X86_LOOKUP_PRIV36,X86_TOKEN_INFO36,X86_ADJUST36,
 X86_SET_DACL36,X86_GET_DACL36,
 X86_PIDL36,X86_PIDL_PATH36,X86_FOLDER36,X86_TASK_FREE36,X86_TASK_ALLOC36,X86_FILEOP36,X86_BROWSE36,X86_EXECUTE36,X86_FILEINFO36,
 X86_OLE_INIT36,X86_OLE_END36,X86_CO_INIT36,X86_CO_INITEX36,X86_CO_END36,X86_ACTIVATE36,X86_LINK36,X86_LINK_END36=X86_LINK36+20,X86_IID36,X86_UI36,X86_FULLPATH36,X86_DISKFREE36,X86_GETMODE36,X86_SETMODE36,X86_ENV_BLOCK36,X86_COPYFILE36,X86_LOADEX36,X86_UILANG36,X86_ADMIN36,X86_WOW36,X86_MACHINE36,X86_DUP_HANDLE36,X86_OPEN_PROCESS36,X86_IMAGE_SIZE36,X86_BUFFER36,X86_SERVICE_QUERY36,X86_MESSAGE_WAIT36,X86_INPUT_IDLE36,X86_TERMINATE36,
};
typedef struct {const char *name;uint8_t arguments,library;} pe32_api1410;
static const pe32_api1410 pe32_kernel1410[]={
 {"ExitProcess",1,0},{"GetLastError",0,0},{"SetLastError",1,0},{"GetCurrentProcessId",0,0},
 {"GetStdHandle",1,0},{"WriteFile",5,0},{"CreateFileW",7,0},{"ReadFile",5,0},
 {"CloseHandle",1,0},{"GetCommandLineW",0,0},
 {"RegOpenKeyExW",5,1},{"RegCreateKeyExW",9,1},{"RegQueryValueExW",6,1},
 {"RegSetValueExW",6,1},{"RegCloseKey",1,1},{"SetUnhandledExceptionFilter",1,0},
 {"VirtualAlloc",4,0},{"VirtualFree",3,0},
 {"CreateThread",6,0},{"ExitThread",1,0},{"GetCurrentThreadId",0,0},{"GetExitCodeThread",2,0},
 {"WaitForSingleObject",2,0},{"CreateEventW",4,0},{"SetEvent",1,0},{"ResetEvent",1,0},
 {"TlsAlloc",0,0},{"TlsGetValue",1,0},{"TlsSetValue",2,0},{"TlsFree",1,0},{"GetTickCount",0,0},
 {"LoadLibraryW",1,0},{"GetProcAddress",2,0},{"FreeLibrary",1,0},
 {"CreateFileA",7,0},{"GetCommandLineA",0,0},{"GetEnvironmentVariableA",3,0},
 {"SetFilePointer",4,0},{"GetSystemTime",1,0},{"GlobalMemoryStatus",1,0},
 {"CreateProcessW",10,0},{"GetExitCodeProcess",2,0},{"GetCurrentDirectoryW",2,0},
 {"CreatePipe",4,0},{"GetHandleInformation",2,0},{"SetHandleInformation",3,0},{"GetTempPathW",2,0},{"LoadLibraryA",1,0},{"VirtualProtect",4,0},
 {"malloc",1,2},{"free",1,2},
 {"MulDiv",3,0},
 {"GetVersion",0,0},
 {"GetFileSize",2,0},
 {"lstrlenA",1,0},
 {"lstrlenW",1,0},
 {"GetSystemDirectoryW",2,0},
 {"GetWindowsDirectoryW",2,0},
 {"GetSystemWindowsDirectoryW",2,0},
 {"GetSystemDirectoryA",2,0},
 {"GetWindowsDirectoryA",2,0},
 {"GetSystemWindowsDirectoryA",2,0},
 {"CreateDirectoryW",2,0},
 {"RemoveDirectoryW",1,0},
 {"DeleteFileW",1,0},
 {"GetFileAttributesW",1,0},
 {"SetFileAttributesW",2,0},
 {"MoveFileW",2,0},
 {"MoveFileExW",3,0},
 {"GetCurrentProcess",0,0},
 {"MultiByteToWideChar",6,0},
 {"WideCharToMultiByte",8,0},
 {"lstrcpyW",2,0},
 {"lstrcatW",2,0},
 {"lstrcmpW",2,0},
 {"CompareFileTime",2,0},{"GetFileTime",4,0},{"SetFileTime",4,0},
 {"InitializeCriticalSection",1,0},{"InitializeCriticalSectionAndSpinCount",2,0},
 {"InitializeCriticalSectionEx",3,0},{"EnterCriticalSection",1,0},
 {"TryEnterCriticalSection",1,0},{"LeaveCriticalSection",1,0},{"DeleteCriticalSection",1,0},
 {"AreFileApisANSI",0,0},{"SetFileApisToANSI",0,0},{"SetFileApisToOEM",0,0},
 {"GetACP",0,0},{"GetOEMCP",0,0},
 {"GetModuleFileNameW",3,0},{"GetModuleFileNameA",3,0},
 {"LocalAlloc",2,0},{"LocalFree",1,0},
 {"FormatMessageW",7,0},{"FormatMessageA",7,0},
 {"GetFileAttributesA",1,0},{"SetFileAttributesA",2,0},
 {"CreateDirectoryA",2,0},{"RemoveDirectoryA",1,0},{"DeleteFileA",1,0},{"MoveFileA",2,0},{"MoveFileExA",3,0},
 {"GetModuleHandleW",1,0},{"GetModuleHandleA",1,0},
 {"SetCurrentDirectoryW",1,0},{"SetCurrentDirectoryA",1,0},{"GetCurrentDirectoryA",2,0},{"GetTempPathA",2,0},
 {"FindFirstFileA",2,0},{"FindFirstFileW",2,0},{"FindNextFileA",2,0},{"FindNextFileW",2,0},{"FindClose",1,0},{"SetEndOfFile",1,0},{"GetProcessAffinityMask",3,0},
 {"GetSystemInfo",1,0},{"GetNativeSystemInfo",1,0},{"GetFileInformationByHandle",2,0},{"WaitForMultipleObjects",4,0},{"Sleep",1,0},{"GetVersionExA",1,0},{"GetVersionExW",1,0},{"CreateEventA",4,0},{"CreateProcessA",10,0},
 {"CreateFileMappingA",6,0},{"CreateFileMappingW",6,0},{"MapViewOfFile",5,0},{"UnmapViewOfFile",1,0},{"RaiseException",4,0},
 {"InterlockedExchange",2,0},{"InterlockedCompareExchange",3,0},{"InterlockedExchangeAdd",2,0},{"InterlockedIncrement",1,0},{"InterlockedDecrement",1,0},
 {"GetStartupInfoA",1,0},{"GetStartupInfoW",1,0},
 {"memcpy",3,2},{"memmove",3,2},{"memset",3,2},{"memcmp",3,2},{"_CxxThrowException",2,2},
 {"strlen",1,2},{"strcmp",2,2},{"strncmp",3,2},{"strchr",2,2},{"strrchr",2,2},{"strstr",2,2},
 {"wcslen",1,2},{"wcscmp",2,2},{"wcsstr",2,2},
 {"_beginthreadex",6,2},{"_endthreadex",1,2},
 {"strcpy",2,2},{"strncpy",3,2},{"strcat",2,2},{"wcscpy",2,2},{"wcsncpy",3,2},{"wcscat",2,2},
 {"?terminate@@YAXXZ",0,2},{"abort",0,2},{"_exit",1,2},{"??1type_info@@UAE@XZ",0,2},{"signal",2,2},{"_XcptFilter",2,2},{"_onexit",1,2},{"_cexit",0,2},{"exit",1,2},{"__getmainargs",5,2},{"__p___initenv",0,2},{"__p__commode",0,2},{"__p__fmode",0,2},{"__set_app_type",1,2},{"_set_error_mode",1,2},{"_amsg_exit",1,2},{"_controlfp",2,2},{"_purecall",0,2},{"FindFirstStreamW",4,0},{"FindNextStreamW",2,0},{"SetDefaultDllDirectories",1,0},{"SetDllDirectoryW",1,0},{"GlobalMemoryStatusEx",1,0},
 {"SysAllocString",1,3},{"SysAllocStringLen",2,3},{"SysAllocStringByteLen",2,3},
 {"SysFreeString",1,3},{"SysStringLen",1,3},{"SysStringByteLen",1,3},{"VariantInit",1,3},{"VariantClear",1,3},{"VariantCopy",2,3},
 {"RegEnumKeyW",4,1},{"RegEnumValueW",8,1},{"RegDeleteKeyW",2,1},{"RegDeleteValueW",2,1},
 {"OpenProcessToken",3,1},{"LookupPrivilegeValueW",3,1},{"GetTokenInformation",5,1},{"AdjustTokenPrivileges",6,1},
 {"SetFileSecurityW",3,1},{"GetFileSecurityW",5,1},
 {"SHGetSpecialFolderLocation",3,4},{"SHGetPathFromIDListW",2,4},{"SHGetFolderPathW",5,4},
 {"CoTaskMemFree",1,5},{"CoTaskMemAlloc",1,5},{"SHFileOperationW",1,4},{"SHBrowseForFolderW",1,4},{"ShellExecuteExW",1,4},{"SHGetFileInfoW",5,4},
 {"OleInitialize",1,5},{"OleUninitialize",0,5},{"CoInitialize",1,5},{"CoInitializeEx",2,5},{"CoUninitialize",0,5},{"CoCreateInstance",5,5},
 /* Private vtable methods. Library 255 is never resolved by import name. */
 {"IShellLinkW::QueryInterface",3,255},
 {"IShellLinkW::AddRef",1,255},
 {"IShellLinkW::Release",1,255},
 {"IShellLinkW::GetPath",5,255},
 {"IShellLinkW::GetIDList",2,255},
 {"IShellLinkW::SetIDList",2,255},
 {"IShellLinkW::GetDescription",3,255},
 {"IShellLinkW::SetDescription",2,255},
 {"IShellLinkW::GetWorkingDirectory",3,255},
 {"IShellLinkW::SetWorkingDirectory",2,255},
 {"IShellLinkW::GetArguments",3,255},
 {"IShellLinkW::SetArguments",2,255},
 {"IShellLinkW::GetHotkey",2,255},
 {"IShellLinkW::SetHotkey",2,255},
 {"IShellLinkW::GetShowCmd",2,255},
 {"IShellLinkW::SetShowCmd",2,255},
 {"IShellLinkW::GetIconLocation",4,255},
 {"IShellLinkW::SetIconLocation",3,255},
 {"IShellLinkW::SetRelativePath",3,255},
 {"IShellLinkW::Resolve",3,255},
 {"IShellLinkW::SetPath",2,255},
 {"IIDFromString",2,5},{"UI bridge",4,255},{"GetFullPathNameW",4,0},{"GetDiskFreeSpaceW",5,0},
 {"GetErrorMode",0,0},{"SetErrorMode",1,0},{"Environment block",2,255},{"CopyFileW",3,0},{"LoadLibraryExW",3,0},
 {"GetUserDefaultUILanguage",0,0},{"IsUserAnAdmin",0,4},
 {"IsWow64Process",2,0},{"IsWow64Process2",3,0},
 {"DuplicateHandle",7,0},{"OpenProcess",3,0},{"Image extent",1,255},{"User buffer",3,255},{"Local service status",2,255},{"Message wait",5,255},{"Input idle",2,255},{"TerminateProcess",2,0},
};
_Static_assert(sizeof(pe32_kernel1410)/sizeof(pe32_kernel1410[0])==X86_TERMINATE36+1,"method slots");
/* Preserve existing entry PCs, DLL/thread/exception returns and the
 * adjacent SEH page. A second RX page has a separate selector range. */
#define EXT_GATE36 (PE32_THUNKS1410+0x2000u)
#define EXT_FIRST36 0xfbu
#define EXT_SELECTOR36 0x200u
_Static_assert(sizeof(pe32_kernel1410)/sizeof(pe32_kernel1410[0])<=EXT_FIRST36+256u,"extended thunks");
static uint32_t gate_address36(unsigned i){
 return i<EXT_FIRST36?PE32_THUNKS1410+i*16u:EXT_GATE36+(i-EXT_FIRST36)*16u;
}
static uint32_t gate_selector36(unsigned i){
 return PE32_GATE_FIRST1410+(i<EXT_FIRST36?i:EXT_SELECTOR36+i-EXT_FIRST36);
}
static unsigned pe32_string25(uint32_t base,const win_pe32_image1410 *image,uint32_t rva,char *out,unsigned cap){
 for(unsigned i=0;i<cap;++i){
  if(rva>=image->bytes||!win_pe32_mapped1410(image,rva,1)||
     user8(base+rva,out+i,1,0))return 1;
  ++rva;
  if(!out[i])return !i;
  if((uint8_t)out[i]<32||(uint8_t)out[i]>126)return 1;
 }
 return 1;
}
static unsigned pe32_name_equal1410(const char *a,const char *b){
 return equal_utf8_143(a,length8(a),b,length8(b))==1;
}
#include "pe32_seh36.inc"
#include "controls36.h"
static const char *pe32_ordinal36(const char *library,unsigned n){
 if(pe32_name_equal1410(library,"shell32.dll")&&n==680)return "IsUserAnAdmin";
 if(pe32_name_equal1410(library,"comctl32.dll")&&n==17)return "InitCommonControls";
 if(!pe32_name_equal1410(library,"oleaut32.dll"))return 0;
 switch(n){
 case 2:return "SysAllocString";
 case 4:return "SysAllocStringLen";
 case 6:return "SysFreeString";
 case 7:return "SysStringLen";
 case 8:return "VariantInit";
 case 9:return "VariantClear";
 case 10:return "VariantCopy";
 case 149:return "SysStringByteLen";
 case 150:return "SysAllocStringByteLen";
 default:return 0;
 }
}
static uint32_t pe32_find_api1410(const char *library,const char *name){
 for(unsigned i=0;i<sizeof(controls_exports36)/sizeof(*controls_exports36);i++)
  if(pe32_name_equal1410(library,controls_exports36[i].library)&&equal8(name,controls_exports36[i].name))
   return controls_exports36[i].address;
 unsigned registry=pe32_name_equal1410(library,"shell32.dll")?4:
  pe32_name_equal1410(library,"ole32.dll")?5:pe32_name_equal1410(library,"oleaut32.dll")?3:pe32_name_equal1410(library,"msvcrt.dll")?2:pe32_name_equal1410(library,"advapi32.dll");
 if(registry==2&&equal8(name,"_adjust_fdiv"))return PE32_FDIV36;
 if(registry==2&&equal8(name,"_commode"))return PE32_COMMODE36;
 if(registry==2&&equal8(name,"_fmode"))return PE32_FMODE36;
 if(registry==2&&equal8(name,"__initenv"))return ARGS_PAGE36;
 if(registry==2&&equal8(name,"_acmdln"))return PE32_CRT_COMMAND36;
 if(registry==2&&equal8(name,"_wcmdln"))return PE32_CRT_COMMAND36+4;
 if(registry==2&&equal8(name,"_errno"))
  return PE32_SEH36+(uint32_t)((uintptr_t)crt36_errno-(uintptr_t)seh36_begin);
 if(registry==2&&equal8(name,"__setusermatherr"))
  return PE32_SEH36+(uint32_t)((uintptr_t)crt36_matherr-(uintptr_t)seh36_begin);
 if(registry==2&&equal8(name,"sqrt"))
  return PE32_SEH36+(uint32_t)((uintptr_t)crt36_sqrt-(uintptr_t)seh36_begin);
 if(registry==2&&equal8(name,"_initterm"))
  return PE32_SEH36+(uint32_t)((uintptr_t)crt36_init-(uintptr_t)seh36_begin);
 if(registry==2&&equal8(name,"_initterm_e"))
  return PE32_SEH36+(uint32_t)((uintptr_t)crt36_init_e-(uintptr_t)seh36_begin);
 if(registry==2&&(equal8(name,"__CxxFrameHandler")||equal8(name,"__CxxFrameHandler3")))
  return PE32_SEH36+(uint32_t)((uintptr_t)crt36_cpp-(uintptr_t)seh36_begin);
 if(registry==2&&equal8(name,"_EH_prolog"))
  return PE32_SEH36+(uint32_t)((uintptr_t)crt36_eh_prolog-(uintptr_t)seh36_begin);
 if(registry==2&&equal8(name,"_except_handler3"))
  return PE32_SEH36+(uint32_t)((uintptr_t)seh36_handler-(uintptr_t)seh36_begin);
 if(!registry&&!pe32_name_equal1410(library,"kernel32.dll")&&
    !pe32_name_equal1410(library,"kernelbase.dll"))return 0;
 for(unsigned i=0;i<sizeof(pe32_kernel1410)/sizeof(*pe32_kernel1410);++i)
  if(registry==pe32_kernel1410[i].library&&equal8(name,pe32_kernel1410[i].name))
   return gate_address36(i);
 return 0;
}
typedef unsigned (*resolve25)(void *,const char *,const char *,uint32_t *);
static unsigned pe32_bind_at25(uint32_t base,const win_pe32_image1410 *image,resolve25 resolve,void *owner){
 win_pe32_directory1410 directory=image->directories[1];
 if(!directory.bytes)return 0;
 unsigned logged=0;
 for(unsigned at=0;at+20<=directory.bytes;at+=20){
  uint32_t descriptor[5];
  if(user8(base+directory.rva+at,descriptor,sizeof(descriptor),0))return 1;
  if(!(descriptor[0]|descriptor[1]|descriptor[2]|descriptor[3]|descriptor[4]))return 0;
  char library[128];
  if(!descriptor[3]||!descriptor[4]||pe32_string25(base,image,descriptor[3],library,sizeof(library)))return 1;
  uint32_t lookup=descriptor[0]?descriptor[0]:descriptor[4],iat=descriptor[4];
  unsigned end=0;
  for(unsigned slot=0;slot<4096;++slot){
   uint32_t entry;
   if(!win_pe32_mapped1410(image,lookup,4)||!win_pe32_mapped1410(image,iat,4)||
      user8(base+lookup,&entry,sizeof(entry),0))return 1;
   if(!entry){end=1;break;}
   char name[160];
   if(entry&0x80000000u){
    if(entry&0x7fff0000u)return 1;
    const char *symbol=pe32_ordinal36(library,entry&0xffffu);
    if(!symbol){
     serial_text("M1410_PE32_UNSUPPORTED_ORDINAL library=");serial_text(library);
     serial_text(" ordinal=");serial_hex(entry&0xffffu);serial_text("\n");
     return 1;
    }
    copy8(name,symbol,sizeof(name));
   }else if(entry>image->bytes-2||pe32_string25(base,image,entry+2,name,sizeof(name)))return 1;
   uint32_t target=pe32_find_api1410(library,name);
   if(!target&&resolve){
    unsigned error=resolve(owner,library,name,&target);
    if(error){
     /* The import strings come from the image. Keep diagnostics single-line. */
     serial_text("PE32_BIND_ERROR library=");
     for(unsigned k=0;k<2;++k){
      const char *part=k?name:library;
      if(k)serial_text(" symbol=");
      char text[160];unsigned j=0;
      for(;j+1<sizeof(text)&&part[j];++j)
       text[j]=part[j]>32&&part[j]<=126?part[j]:'?';
      text[j]=0;serial_text(text);
     }
     serial_text(" error=");serial_hex(error);serial_text("\n");
     return error;
    }
   }
   if(!target){
    serial_text("M1410_PE32_UNSUPPORTED_IMPORT library=");serial_text(library);
    serial_text(" symbol=");serial_text(name);serial_text("\n");
    return 1;
   }
   if(user8(base+iat,&target,sizeof(target),1))return 1;
   if(pe32_trace20()&&logged++<128){
    uint32_t actual;
    if(user8(base+iat,&actual,4,0)||actual!=target)return 1;
    serial_text("PE32_IMPORT ");serial_text(library);serial_text(" ");serial_text(name);
    pe32_field20(iat);pe32_field20(actual);serial_text("\n");
   }
   lookup+=4;iat+=4;
  }
  if(!end)return 1;
 }
 return 1;
}
static unsigned pe32_bind_imports1410(const win_pe32_image1410 *image){
 return pe32_bind_at25(pe32_base36(image),image,0,0);
}
static unsigned pe32_install_thunks1410(void){
 /* Map immutable code and separate private NX state for each address space. */
 _Static_assert(CONTROLS_BASE36+sizeof(controls_image36)<=CONTROLS_STATE36,"i386 code overlaps NX data");
 _Static_assert(CONTROLS_STATE36+CONTROLS_DATA36<=W8_PE32_IMAGE1410,"i386 runtime overlaps PE relocation area");
 uint32_t code=CONTROLS_BASE36,state=CONTROLS_STATE36;
 uint32_t bridge[]={PE32_THUNKS1410+16*X86_UI36,PE32_THUNKS1410+16*X86_SET_ERROR1410,
                     PE32_THUNKS1410+16*X86_ALLOC22,PE32_THUNKS1410+16*X86_FREE22,
                     PE32_THUNKS1410+16*X86_TID24,PE32_THUNKS1410+16*X86_TICKS24,
  spaces142[active_space142]->compat_image36,spaces142[active_space142]->compat_size36,
  PE32_THUNKS1410+16*X86_FULLPATH36,PE32_THUNKS1410+16*X86_CREATE_FILE1410,
  PE32_THUNKS1410+16*X86_CLOSE_HANDLE1410,PE32_THUNKS1410+16*X86_GET_ERROR1410,
  PE32_THUNKS1410+16*X86_ENV_BLOCK36,PE32_THUNKS1410+16*X86_GETATTR36,
  PE32_THUNKS1410+16*X86_MODNAME_W36,
  PE32_THUNKS1410+16*X86_READ1410,PE32_THUNKS1410+16*X86_WRITE1410,
  PE32_THUNKS1410+16*X86_MOVEEX36,PE32_THUNKS1410+16*X86_DELETE36,
  PE32_THUNKS1410+16*X86_REG_OPEN1410,PE32_THUNKS1410+16*X86_REG_QUERY1410,
  PE32_THUNKS1410+16*X86_REG_CLOSE1410,gate_address36(X86_IMAGE_SIZE36),gate_address36(X86_PID1410),gate_address36(X86_BUFFER36),gate_address36(X86_SERVICE_QUERY36),gate_address36(X86_MESSAGE_WAIT36),gate_address36(X86_INPUT_IDLE36),
  gate_address36(X86_LOCAL_ALLOC36),gate_address36(X86_LOCAL_FREE36),
  gate_address36(X86_FILESIZE36),gate_address36(X86_SEEK26)};
 unsigned bytes=(sizeof(controls_image36)+4095u)&~4095u;
 if(map8(code,bytes,3)||map8(state,CONTROLS_DATA36,3)||
    user8(state,bridge,sizeof(bridge),1)||user8(code,(void*)controls_image36,sizeof(controls_image36),1))return 1;
 for(unsigned offset=0;offset<bytes;offset+=4096){
  uint64_t *entry=pte8(code+offset,0);
  *entry=(*entry&UINT64_C(0x000ffffffffff000))|5;
 }
 if(map8(PE32_THUNKS1410,4096,3)||map8(EXT_GATE36,4096,3))return 1;
 for(unsigned i=0;i<sizeof(pe32_kernel1410)/sizeof(*pe32_kernel1410);++i){
  uint8_t stub[16]={0xb8,0,0,0,0,0xcd,0x80,0xc2,0,0,0xcc,0xcc,0xcc,0xcc,0xcc,0xcc};
  uint32_t call=gate_selector36(i);
  memcpy(stub+1,&call,4);/* i386 CRT callers remove their own arguments. */
  if(pe32_kernel1410[i].library==2&&i!=X86_THROW36)stub[7]=0xc3;
  else stub[8]=(uint8_t)(pe32_kernel1410[i].arguments*4);
  if(user8(gate_address36(i),stub,sizeof(stub),1))return 1;
 }
 uint8_t exit_return[]={0x50,0x6a,0,0xb8,0,0,0,0,0xcd,0x80,0xcc};
 uint32_t exit_call=PE32_GATE_FIRST1410+X86_EXIT1410;
 memcpy(exit_return+4,&exit_call,4);
 if(user8(PE32_EXIT_RETURN1410,exit_return,sizeof(exit_return),1))return 1;
 exit_call=PE32_GATE_FIRST1410+X86_EXIT_THREAD24;
 memcpy(exit_return+4,&exit_call,4);
 if(user8(PE32_THREAD_RETURN24,exit_return,sizeof(exit_return),1))return 1;
 exit_call=X86_RESUME25;
 memcpy(exit_return+4,&exit_call,4);
 if(user8(PE32_DLL_RETURN25,exit_return,sizeof(exit_return),1))return 1;
 uint32_t filter_return=PE32_EXCEPTION_RESUME1410;
 memcpy(exit_return+4,&filter_return,4);
 if(user8(PE32_EXCEPTION_RETURN1410,exit_return,sizeof(exit_return),1))return 1;
 uint64_t *ext=pte8(EXT_GATE36,0);
 *ext=(*ext&UINT64_C(0x000ffffffffff000))|5;
 uint64_t *pte=pte8(PE32_THUNKS1410,0);
 *pte=(*pte&UINT64_C(0x000ffffffffff000))|5;
 return 0;
}
/* Keep command conversion and FP scratch space off the stack while
 * PE mapping can trigger nested storage interrupts. */
static __attribute__((noinline)) unsigned pe32_command36(void){
 uint16_t command[1200];
 unsigned at=0,used=0,length=length8(input8.startup_command);
 while(at<length){
  uint32_t code;
  if(!decode_utf8_143(input8.startup_command,length,&at,&code)||
     !encode_utf16_143(code,command,1199,&used))return 1;
 }
 command[used]=0;
 /* Initialise writable CRT data exports before any user entry point.
  * The pointers and both argument buffers are private to this process. */
 uint32_t slots[2]={COMMAND_A26,PE32_COMMAND1410};
 uint32_t adjust=pe32_fdiv36();
 uint32_t modes[2]={0,0};
 if(length>=PE32_COMMODE36-COMMAND_A26||map8(COMMAND_A26,4096,3)||
    user8(PE32_COMMODE36,modes,sizeof(modes),1)||
    user8(PE32_FDIV36,&adjust,sizeof(adjust),1)||
    user8(COMMAND_A26,input8.startup_command,length+1,1)||
    user8(PE32_CRT_COMMAND36,slots,sizeof(slots),1))return 1;
 if(user8(PE32_COMMAND1410,command,(used+1)*sizeof(*command),1))return 1;
 return 0;
}
static inline unsigned pe32_start1410(const char *source,uint64_t *entry,uint64_t *stack,unsigned reviewed){
 win_pe32_image1410 image;
 if(!(reviewed?pe32_reviewed36(source,&image):pe32_parse_file1410(source,&image))||
    image.directories[9].bytes||image.directories[14].bytes)return 1;
 const uint32_t base=pe32_base36(&image);
 spaces142[active_space142]->compat_image36=base;
 spaces142[active_space142]->compat_size36=image.bytes;
 /* Preserve the validated extent before any user-mode header changes. */
 spaces142[active_space142]->compat_headers36=(image.headers+4095u)&~4095u;
 if(pe32_map1410(source,&image)||pe32_install_thunks1410()||install_seh36()||
    pe32_bind_imports1410(&image)||pe32_protect1410(base,&image)||
    map8(PE32_STACK1410-PE32_STACK_BYTES1410,PE32_STACK_BYTES1410,3)||map8(PE32_TEB1410,4096,3)||map8(PE32_PEB36,4096,3))return 1;
 /* Record data extents from the checked image, never from mutable guest headers. */
 private_space142 *space36=spaces142[active_space142];
 _Static_assert(sizeof(space36->compat_data36)/sizeof(space36->compat_data36[0])>=WIN_PE32_SECTIONS1410,"PE32 data extents");
 unsigned used36=0;
 for(unsigned i=0;i<image.sections;++i){
  const win_pe32_section1410 *s=image.section+i;
  if(!(s->flags&0x80000000u))continue;
  uint32_t start=base+s->rva;
  if(reviewed&&(s->flags&0x20000000u))space36->seal_mask36|=UINT32_C(1)<<used36;
  space36->compat_data36[used36].start=start;
  space36->compat_data36[used36++].end=start+((s->size+4095u)&~4095u);
 }
 uint32_t teb[16]={0};
 teb[0]=UINT32_MAX;teb[1]=PE32_STACK1410;teb[2]=PE32_STACK1410-PE32_STACK_BYTES1410;
 teb[6]=PE32_TEB1410;teb[8]=input8.process_id;
 teb[12]=PE32_PEB36;
 uint32_t image_base36=base;
 if(user8(PE32_TEB1410,teb,sizeof(teb),1)||
    user8(PE32_PEB36+8,&image_base36,sizeof(image_base36),1)||
    peb_version36(PE32_PEB36+0xa4))return 1;
 if(pe32_command36())return 1;
 uint32_t returning=PE32_EXIT_RETURN1410;
 *entry=base+image.entry;*stack=PE32_STACK1410-4;
 return user8(*stack,&returning,sizeof(returning),1);
}
