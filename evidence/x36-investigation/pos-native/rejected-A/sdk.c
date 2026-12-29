#include <windows.h>
#include <commctrl.h>
#include <stddef.h>
_Static_assert(sizeof(INITCOMMONCONTROLSEX)==8,"registration");
_Static_assert(ICC_PROGRESS_CLASS==32,"groups");
_Static_assert(PBM_SETPOS==0x402 && PBM_GETPOS==0x408,"positions");
_Static_assert(sizeof(WNDCLASSW)==(sizeof(void*)==4?40:72),"class");
_Static_assert(offsetof(WNDCLASSW,lpfnWndProc)==sizeof(void*),"procedure");
_Static_assert(offsetof(WNDCLASSW,lpszClassName)==(sizeof(void*)==4?36:64),"name");


static BOOL (WINAPI *pos)(HWND,HWND,int,int,int,int,UINT)=SetWindowPos;
static BOOL (WINAPI *show)(HWND,int)=ShowWindow;
_Static_assert(SWP_NOZORDER==4 && SWP_NOACTIVATE==16 && SWP_NOSIZE==1 && SWP_NOMOVE==2 && SW_HIDE==0 && SW_SHOW==5,"flags");
