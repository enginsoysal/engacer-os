#include <windows.h>
#include <commctrl.h>
#include <stddef.h>
_Static_assert(sizeof(INITCOMMONCONTROLSEX)==8,"registration");
_Static_assert(ICC_PROGRESS_CLASS==32,"groups");
_Static_assert(PBM_SETPOS==0x402 && PBM_GETPOS==0x408,"positions");
_Static_assert(sizeof(WNDCLASSW)==(sizeof(void*)==4?40:72),"class");
_Static_assert(offsetof(WNDCLASSW,lpfnWndProc)==sizeof(void*),"procedure");
_Static_assert(offsetof(WNDCLASSW,lpszClassName)==(sizeof(void*)==4?36:64),"name");


_Static_assert(sizeof(PAINTSTRUCT)==(sizeof(void*)==4?64:72),"paint");
_Static_assert(offsetof(PAINTSTRUCT,rcPaint)==sizeof(void*)+4,"rectangle");
_Static_assert(offsetof(PAINTSTRUCT,rgbReserved)==sizeof(void*)+28,"reserved");
_Static_assert(sizeof(LOGBRUSH)==(sizeof(void*)==4?12:16),"brush");
_Static_assert(BS_HATCHED==2 && BS_SOLID==0 && WM_PAINT==15,"values");
