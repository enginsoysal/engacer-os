#include <windows.h>
#include <commctrl.h>
#include <stddef.h>
_Static_assert(sizeof(INITCOMMONCONTROLSEX)==8,"registration");
_Static_assert(ICC_PROGRESS_CLASS==32,"groups");
_Static_assert(PBM_SETPOS==0x402 && PBM_GETPOS==0x408,"positions");
_Static_assert(sizeof(WNDCLASSW)==(sizeof(void*)==4?40:72),"class");
_Static_assert(offsetof(WNDCLASSW,lpfnWndProc)==sizeof(void*),"procedure");
_Static_assert(offsetof(WNDCLASSW,lpszClassName)==(sizeof(void*)==4?36:64),"name");


_Static_assert(sizeof(MSGBOXPARAMSW)==(sizeof(void*)==4?40:80),"descriptor");
_Static_assert(offsetof(MSGBOXPARAMSW,dwStyle)==sizeof(void*)*5,"style");
_Static_assert(offsetof(MSGBOXPARAMSW,dwLanguageId)==sizeof(void*)*9,"language");
_Static_assert(MB_YESNO==4 && MB_OKCANCEL==1 && MB_DEFBUTTON2==256,"style constants");
_Static_assert(IDYES==6 && IDNO==7 && IDCANCEL==2,"results");
