#include <windows.h>
#include <commctrl.h>
#include <stddef.h>
_Static_assert(sizeof(INITCOMMONCONTROLSEX)==8,"registration");
_Static_assert(ICC_PROGRESS_CLASS==32,"groups");
_Static_assert(PBM_SETPOS==0x402 && PBM_GETPOS==0x408,"positions");
_Static_assert(sizeof(WNDCLASSW)==(sizeof(void*)==4?40:72),"class");
_Static_assert(offsetof(WNDCLASSW,lpfnWndProc)==sizeof(void*),"procedure");
_Static_assert(offsetof(WNDCLASSW,lpszClassName)==(sizeof(void*)==4?36:64),"name");


_Static_assert(sizeof(SIZE)==8 && sizeof(RECT)==16,"geom");
_Static_assert(DT_SINGLELINE==32 && DT_NOPREFIX==2048 && DT_CENTER==1 && DT_VCENTER==4 && DT_CALCRECT==1024,"text");
_Static_assert(TRANSPARENT==1 && OPAQUE==2 && CLR_INVALID==0xffffffffu,"gdi");
