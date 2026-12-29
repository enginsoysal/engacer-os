#include <windows.h>
#include <commctrl.h>
#include <stddef.h>
_Static_assert(sizeof(INITCOMMONCONTROLSEX)==8,"registration");
_Static_assert(ICC_PROGRESS_CLASS==32,"groups");
_Static_assert(PBM_SETPOS==0x402 && PBM_GETPOS==0x408,"positions");
_Static_assert(sizeof(WNDCLASSW)==(sizeof(void*)==4?40:72),"class");
_Static_assert(offsetof(WNDCLASSW,lpfnWndProc)==sizeof(void*),"procedure");
_Static_assert(offsetof(WNDCLASSW,lpszClassName)==(sizeof(void*)==4?36:64),"name");


static UINT_PTR (WINAPI *set)(HWND,UINT_PTR,UINT,TIMERPROC)=SetTimer;
static BOOL (WINAPI *kill)(HWND,UINT_PTR)=KillTimer;
static BOOL (WINAPI *leave)(UINT,DWORD)=ExitWindowsEx;
_Static_assert(WM_TIMER==0x113 && EWX_SHUTDOWN==1 && EWX_REBOOT==2,"timer constants");
