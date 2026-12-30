#include <windows.h>
#include <commctrl.h>
#include <stddef.h>
_Static_assert(sizeof(INITCOMMONCONTROLSEX)==8,"registration");
_Static_assert(ICC_PROGRESS_CLASS==32,"groups");
_Static_assert(PBM_SETPOS==0x402 && PBM_GETPOS==0x408,"positions");
_Static_assert(sizeof(WNDCLASSW)==(sizeof(void*)==4?40:72),"class");
_Static_assert(offsetof(WNDCLASSW,lpfnWndProc)==sizeof(void*),"procedure");
_Static_assert(offsetof(WNDCLASSW,lpszClassName)==(sizeof(void*)==4?36:64),"name");

static BOOL(WINAPI *wow)(HANDLE,PBOOL)=IsWow64Process;
static BOOL(WINAPI *wow2)(HANDLE,USHORT*,USHORT*)=IsWow64Process2;
_Static_assert(IMAGE_FILE_MACHINE_I386==0x14c && IMAGE_FILE_MACHINE_AMD64==0x8664,"machine numbers");
static BOOL(WINAPI *duph)(HANDLE,HANDLE,HANDLE,LPHANDLE,DWORD,BOOL,DWORD)=DuplicateHandle;
static HANDLE(WINAPI *openh)(DWORD,BOOL,DWORD)=OpenProcess;
