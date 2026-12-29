#include <windows.h>
#include <commctrl.h>
#include <stddef.h>
_Static_assert(sizeof(INITCOMMONCONTROLSEX)==8,"registration");
_Static_assert(ICC_PROGRESS_CLASS==32,"groups");
_Static_assert(PBM_SETPOS==0x402 && PBM_GETPOS==0x408,"positions");
_Static_assert(sizeof(WNDCLASSW)==(sizeof(void*)==4?40:72),"class");
_Static_assert(offsetof(WNDCLASSW,lpfnWndProc)==sizeof(void*),"procedure");
_Static_assert(offsetof(WNDCLASSW,lpszClassName)==(sizeof(void*)==4?36:64),"name");


_Static_assert(sizeof(RECT)==16 && SPI_GETWORKAREA==48,"area");
_Static_assert(SM_CXSCREEN==0 && SM_CYSCREEN==1 && SM_CXVIRTUALSCREEN==78 && SM_CYVIRTUALSCREEN==79,"metrics");
_Static_assert(HORZRES==8 && VERTRES==10 && BITSPIXEL==12 && PLANES==14 && LOGPIXELSX==88 && LOGPIXELSY==90,"caps");
