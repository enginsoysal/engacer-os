#include <windows.h>
#include <commctrl.h>
#include <stddef.h>
_Static_assert(sizeof(INITCOMMONCONTROLSEX)==8,"registration");
_Static_assert(ICC_PROGRESS_CLASS==32,"groups");
_Static_assert(PBM_SETPOS==0x402 && PBM_GETPOS==0x408,"positions");
_Static_assert(sizeof(WNDCLASSW)==(sizeof(void*)==4?40:72),"class");
_Static_assert(offsetof(WNDCLASSW,lpfnWndProc)==sizeof(void*),"procedure");
_Static_assert(offsetof(WNDCLASSW,lpszClassName)==(sizeof(void*)==4?36:64),"name");


_Static_assert(GMEM_MOVEABLE==2 && GMEM_ZEROINIT==64 && GMEM_DISCARDED==0x4000 && GMEM_INVALID_HANDLE==0x8000,"GMEM");
_Static_assert(ERROR_DISCARDED==157 && ERROR_NOT_LOCKED==158,"error codes");
