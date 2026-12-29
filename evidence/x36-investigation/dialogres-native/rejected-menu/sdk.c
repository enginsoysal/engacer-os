#include <windows.h>
#include <commctrl.h>
#include <stddef.h>
_Static_assert(sizeof(INITCOMMONCONTROLSEX)==8,"registration");
_Static_assert(ICC_PROGRESS_CLASS==32,"groups");
_Static_assert(PBM_SETPOS==0x402 && PBM_GETPOS==0x408,"positions");
_Static_assert(sizeof(WNDCLASSW)==(sizeof(void*)==4?40:72),"class");
_Static_assert(offsetof(WNDCLASSW,lpfnWndProc)==sizeof(void*),"procedure");
_Static_assert(offsetof(WNDCLASSW,lpszClassName)==(sizeof(void*)==4?36:64),"name");


static HMENU (WINAPI *sys)(HWND,BOOL)=GetSystemMenu;
_Static_assert(SC_CLOSE==0xf060 && SC_MINIMIZE==0xf020 && SC_MAXIMIZE==0xf030 && SC_RESTORE==0xf120 && WM_SYSCOMMAND==0x112,"system menu constants");
