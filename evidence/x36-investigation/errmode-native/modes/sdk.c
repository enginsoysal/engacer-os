#include <windows.h>
#include <commctrl.h>
#include <stddef.h>
_Static_assert(sizeof(INITCOMMONCONTROLSEX)==8,"registration");
_Static_assert(ICC_PROGRESS_CLASS==32,"groups");
_Static_assert(PBM_SETPOS==0x402 && PBM_GETPOS==0x408,"positions");
_Static_assert(sizeof(WNDCLASSW)==(sizeof(void*)==4?40:72),"class");
_Static_assert(offsetof(WNDCLASSW,lpfnWndProc)==sizeof(void*),"procedure");
_Static_assert(offsetof(WNDCLASSW,lpszClassName)==(sizeof(void*)==4?36:64),"name");


static UINT (WINAPI *set)(UINT)=SetErrorMode;
static UINT (WINAPI *get)(void)=GetErrorMode;
_Static_assert(CREATE_DEFAULT_ERROR_MODE==0x4000000 && SEM_NOGPFAULTERRORBOX==2 && SEM_NOOPENFILEERRORBOX==32768,"mode");
_Static_assert(sizeof(STARTUPINFOW)==(sizeof(void*)==4?68:104),"startup");
