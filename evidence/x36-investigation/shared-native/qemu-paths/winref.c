/* Isolated API reference, current process only. */
typedef unsigned U;
typedef __UINTPTR_TYPE__ H;
#define API __declspec(dllimport) __stdcall
API U SetErrorMode(U);
API H GetCurrentProcess(void);
API U GetExitCodeProcess(H,U*);
API U GetLastError(void);
API void SetLastError(U);
API void ExitProcess(U);
void entry(void){
    SetErrorMode(0x8003);
    H h=GetCurrentProcess();
    U v=0x4ab251ed;
    if(h!=(H)-1)ExitProcess(321);
    SetLastError(0);
    U ok=GetExitCodeProcess(MODE==2?0:h,MODE==1?0:&v);
    U err=GetLastError();
    if(ok)ExitProcess(v);
    if(v!=0x4ab251ed)ExitProcess(322);
    ExitProcess(err);
}

