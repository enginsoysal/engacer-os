#include <windows.h>
#include <commctrl.h>
#include <stddef.h>
_Static_assert(sizeof(INITCOMMONCONTROLSEX)==8,"registration");
_Static_assert(ICC_PROGRESS_CLASS==32,"groups");
_Static_assert(PBM_SETPOS==0x402 && PBM_GETPOS==0x408,"positions");
_Static_assert(sizeof(WNDCLASSW)==(sizeof(void*)==4?40:72),"class");
_Static_assert(offsetof(WNDCLASSW,lpfnWndProc)==sizeof(void*),"procedure");
_Static_assert(offsetof(WNDCLASSW,lpszClassName)==(sizeof(void*)==4?36:64),"name");


_Static_assert(sizeof(MSG)==(sizeof(void*)==4?28:48),"MSG");
_Static_assert(offsetof(MSG,pt)==(sizeof(void*)==4?20:36),"point");
_Static_assert(offsetof(MSG,wParam)==sizeof(void*)*2,"wparam");
_Static_assert(WM_QUIT==18 && PM_REMOVE==1 && PM_NOREMOVE==0,"flags");
