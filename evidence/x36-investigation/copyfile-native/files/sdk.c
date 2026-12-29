#include <windows.h>
#include <commctrl.h>
#include <stddef.h>
_Static_assert(sizeof(INITCOMMONCONTROLSEX)==8,"registration");
_Static_assert(ICC_PROGRESS_CLASS==32,"groups");
_Static_assert(PBM_SETPOS==0x402 && PBM_GETPOS==0x408,"positions");
_Static_assert(sizeof(WNDCLASSW)==(sizeof(void*)==4?40:72),"class");
_Static_assert(offsetof(WNDCLASSW,lpfnWndProc)==sizeof(void*),"procedure");
_Static_assert(offsetof(WNDCLASSW,lpszClassName)==(sizeof(void*)==4?36:64),"name");


static BOOL (WINAPI *copy)(LPCWSTR,LPCWSTR,BOOL)=CopyFileW;
_Static_assert(FILE_ATTRIBUTE_READONLY==1 && FILE_ATTRIBUTE_ARCHIVE==32 && FILE_ATTRIBUTE_HIDDEN==2,"metadata");
