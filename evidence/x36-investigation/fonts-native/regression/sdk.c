#include <windows.h>
#include <commctrl.h>
#include <stddef.h>
_Static_assert(sizeof(INITCOMMONCONTROLSEX)==8,"registration");
_Static_assert(ICC_PROGRESS_CLASS==32,"groups");
_Static_assert(PBM_SETPOS==0x402 && PBM_GETPOS==0x408,"positions");
_Static_assert(sizeof(WNDCLASSW)==(sizeof(void*)==4?40:72),"class");
_Static_assert(offsetof(WNDCLASSW,lpfnWndProc)==sizeof(void*),"procedure");
_Static_assert(offsetof(WNDCLASSW,lpszClassName)==(sizeof(void*)==4?36:64),"name");


static HANDLE (WINAPI *load)(HINSTANCE,LPCWSTR,UINT,int,int,UINT)=LoadImageW;
static BOOL (WINAPI *display)(HDC,int,int,HICON,int,int,UINT,HBRUSH,UINT)=DrawIconEx;
static BOOL (WINAPI *drop)(HICON)=DestroyIcon;
_Static_assert(DI_NORMAL==3 && IMAGE_ICON==1 && IMAGE_BITMAP==0,"image constants");
