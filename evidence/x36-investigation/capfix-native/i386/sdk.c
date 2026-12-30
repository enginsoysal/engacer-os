#include <windows.h>
static DWORD(WINAPI *size)(LPCWSTR,LPDWORD)=GetFileVersionInfoSizeW;
static BOOL(WINAPI *query)(LPCVOID,LPCWSTR,LPVOID*,PUINT)=VerQueryValueW;
static BOOL(WINAPI *get)(LPCWSTR,DWORD,DWORD,LPVOID)=GetFileVersionInfoW;
