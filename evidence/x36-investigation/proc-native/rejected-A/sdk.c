#include <windows.h>
#include <commctrl.h>
#include <stddef.h>
_Static_assert(sizeof(INITCOMMONCONTROLSEX)==8,"registration");
_Static_assert(ICC_PROGRESS_CLASS==32,"groups");
_Static_assert(PBM_SETPOS==0x402 && PBM_GETPOS==0x408,"positions");
_Static_assert(sizeof(WNDCLASSW)==(sizeof(void*)==4?40:72),"class");
_Static_assert(offsetof(WNDCLASSW,lpfnWndProc)==sizeof(void*),"procedure");
_Static_assert(offsetof(WNDCLASSW,lpszClassName)==(sizeof(void*)==4?36:64),"name");


_Static_assert(GWLP_WNDPROC==-4 && GWLP_USERDATA==-21 && GWL_STYLE==-16 && WM_GETTEXT==13,"window constants");
_Static_assert(sizeof(WNDPROC)==sizeof(void*),"pointer width");
