#include <windows.h>
#include <commctrl.h>
#include <stddef.h>
_Static_assert(sizeof(INITCOMMONCONTROLSEX)==8,"registration");
_Static_assert(ICC_PROGRESS_CLASS==32,"groups");
_Static_assert(PBM_SETPOS==0x402 && PBM_GETPOS==0x408,"positions");
_Static_assert(sizeof(WNDCLASSW)==(sizeof(void*)==4?40:72),"class");
_Static_assert(offsetof(WNDCLASSW,lpfnWndProc)==sizeof(void*),"procedure");
_Static_assert(offsetof(WNDCLASSW,lpszClassName)==(sizeof(void*)==4?36:64),"name");


static HWND (WINAPI *create)(HINSTANCE,LPCWSTR,HWND,DLGPROC,LPARAM)=CreateDialogParamW;
static INT_PTR (WINAPI *dialog)(HINSTANCE,LPCWSTR,HWND,DLGPROC,LPARAM)=DialogBoxParamW;
static BOOL (WINAPI *end)(HWND,INT_PTR)=EndDialog;
_Static_assert(IDOK==1 && IDCANCEL==2 && WM_INITDIALOG==0x110 && WM_COMMAND==0x111,"dialog constants");
