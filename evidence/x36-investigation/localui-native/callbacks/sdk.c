#include <windows.h>
#include <commctrl.h>
#include <stddef.h>
_Static_assert(sizeof(INITCOMMONCONTROLSEX)==8,"registration");
_Static_assert(ICC_PROGRESS_CLASS==32,"groups");
_Static_assert(PBM_SETPOS==0x402 && PBM_GETPOS==0x408,"positions");
_Static_assert(sizeof(WNDCLASSW)==(sizeof(void*)==4?40:72),"class");
_Static_assert(offsetof(WNDCLASSW,lpfnWndProc)==sizeof(void*),"procedure");
_Static_assert(offsetof(WNDCLASSW,lpszClassName)==(sizeof(void*)==4?36:64),"name");

#include <winternl.h>
_Static_assert(sizeof(OSVERSIONINFOA)==148 && sizeof(OSVERSIONINFOEXA)==156 && sizeof(OSVERSIONINFOW)==276 && sizeof(OSVERSIONINFOEXW)==284,"version info");
static int(WINAPI *gname)(HWND,LPWSTR,int)=GetClassNameW;
static DWORD(WINAPI *gthread)(HWND,LPDWORD)=GetWindowThreadProcessId;

_Static_assert(sizeof(CWPSTRUCT)==(sizeof(void*)==4?16:32),"pre");
_Static_assert(sizeof(CWPRETSTRUCT)==(sizeof(void*)==4?20:40),"ret");
_Static_assert(WH_CALLWNDPROC==4&&WH_CALLWNDPROCRET==12&&WH_GETMESSAGE==3,"events");
