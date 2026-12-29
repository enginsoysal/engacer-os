#include <windows.h>
#include <commctrl.h>
#include <stddef.h>
_Static_assert(sizeof(INITCOMMONCONTROLSEX)==8,"registration");
_Static_assert(ICC_PROGRESS_CLASS==32,"groups");
_Static_assert(PBM_SETPOS==0x402 && PBM_GETPOS==0x408,"positions");
_Static_assert(sizeof(WNDCLASSW)==(sizeof(void*)==4?40:72),"class");
_Static_assert(offsetof(WNDCLASSW,lpfnWndProc)==sizeof(void*),"procedure");
_Static_assert(offsetof(WNDCLASSW,lpszClassName)==(sizeof(void*)==4?36:64),"name");


static HWND (WINAPI *findit)(HWND,HWND,LPCWSTR,LPCWSTR)=FindWindowExW;
static LRESULT (WINAPI *sendit)(HWND,UINT,WPARAM,LPARAM,UINT,UINT,PDWORD_PTR)=SendMessageTimeoutW;
_Static_assert(SMTO_ERRORONEXIT==32 && SMTO_ABORTIFHUNG==2 && WM_APP==0x8000,"route constants");
