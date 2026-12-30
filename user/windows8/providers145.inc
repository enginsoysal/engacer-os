/* Stable existing provider IDs; additional names are ABI refusal namespaces. */
static const char*const provider_names145[]={"","kernel32.dll","msvcrt.dll","oleaut32.dll","user32.dll","advapi32.dll","comctl32.dll","comdlg32.dll","gdi32.dll","ole32.dll","shell32.dll","mpr.dll","bcrypt.dll","crypt32.dll","dbghelp.dll","dwmapi.dll","gdiplus.dll","imm32.dll","msimg32.dll","sensapi.dll","shlwapi.dll","uiautomationcore.dll","urlmon.dll","uxtheme.dll","version.dll","wininet.dll","winspool.drv","wintrust.dll","activeds.dll","netapi32.dll","ntdll.dll","wtsapi32.dll"
#ifdef ENGINE_M14
 ,"winmm.dll","winhvplatform.dll","engacergpu.dll","d3d9.dll","bcryptprimitives.dll","ws2_32.dll","pdh.dll","mswsock.dll","psapi.dll","iphlpapi.dll","powrprof.dll","secur32.dll","wsock32.dll","rpcrt4.dll"
#endif
};
#ifdef ENGINE_M14
#define PROVIDERS145 46u
#else
#define PROVIDERS145 32u
#endif
