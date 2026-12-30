#include <windows.h>
static BOOL (WINAPI *q)(HANDLE,UINT)=TerminateProcess;
_Static_assert(PROCESS_TERMINATE==1 && SYNCHRONIZE==0x100000 && ERROR_ACCESS_DENIED==5 && STILL_ACTIVE==259,"contract");
