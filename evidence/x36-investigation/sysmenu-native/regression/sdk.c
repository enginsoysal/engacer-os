#include <windows.h>
#include <commctrl.h>
#include <stddef.h>
_Static_assert(sizeof(INITCOMMONCONTROLSEX)==8,"registration");
_Static_assert(ICC_PROGRESS_CLASS==32,"groups");
_Static_assert(PBM_SETPOS==0x402 && PBM_GETPOS==0x408,"positions");
_Static_assert(sizeof(WNDCLASSW)==(sizeof(void*)==4?40:72),"class");
_Static_assert(offsetof(WNDCLASSW,lpfnWndProc)==sizeof(void*),"procedure");
_Static_assert(offsetof(WNDCLASSW,lpszClassName)==(sizeof(void*)==4?36:64),"name");


static ATOM (WINAPI *reg)(const WNDCLASSW*)=RegisterClassW;
static BOOL (WINAPI *unreg)(LPCWSTR,HINSTANCE)=UnregisterClassW;
static DWORD (WINAPI *get)(HWND,int)=GetClassLongW;
static DWORD (WINAPI *set)(HWND,int,LONG)=SetClassLongW;
_Static_assert(GCLP_HCURSOR==-12 && WM_NCCREATE==129 && WM_CREATE==1 && WM_DESTROY==2 && WM_NCDESTROY==130,"class constants");
