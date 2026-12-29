#include <windows.h>
#include <commctrl.h>
#include <stddef.h>
_Static_assert(sizeof(INITCOMMONCONTROLSEX)==8,"registration");
_Static_assert(ICC_PROGRESS_CLASS==32,"groups");
_Static_assert(PBM_SETPOS==0x402 && PBM_GETPOS==0x408,"positions");
_Static_assert(sizeof(WNDCLASSW)==(sizeof(void*)==4?40:72),"class");
_Static_assert(offsetof(WNDCLASSW,lpfnWndProc)==sizeof(void*),"procedure");
_Static_assert(offsetof(WNDCLASSW,lpszClassName)==(sizeof(void*)==4?36:64),"name");


_Static_assert(MF_POPUP==16 && MF_STRING==0 && MF_BYCOMMAND==0 && MF_BYPOSITION==1024 && MF_DISABLED==2 && MF_GRAYED==1,"menu flags");
_Static_assert(ERROR_INVALID_MENU_HANDLE==1401 && ERROR_INVALID_PARAMETER==87,"error codes");
