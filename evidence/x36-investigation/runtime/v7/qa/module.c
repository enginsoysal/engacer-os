/* Independent PE32 lifetime fixture. */
typedef unsigned U;
typedef void *H;
#define API __declspec(dllimport) __stdcall
API H LoadLibraryA(const char*);
API H GetProcAddress(H,const char*);
API int FreeLibrary(H);
API U GetLastError(void);
__declspec(noreturn) API void ExitProcess(U);
typedef U (__stdcall *Query)(void);
void entry(void){
    H a=LoadLibraryA("KERNEL32.DLL");
    if(!a)ExitProcess(201);
    H b=LoadLibraryA("kernel32.dll");
    if(b!=a)ExitProcess(202);
    Query before=(Query)GetProcAddress(a,"GetCurrentProcessId");
    if(!before)ExitProcess(203);
    U pid=before();
    if(!pid)ExitProcess(204);
    if(!FreeLibrary(a))ExitProcess(205);
    Query after=(Query)GetProcAddress(b,"GetCurrentProcessId");
    if(!after||after()!=pid)ExitProcess(206);
    if(!FreeLibrary(b))ExitProcess(207);
    if(FreeLibrary(b)||GetLastError()!=6)ExitProcess(208);
    if(GetProcAddress(b,"GetCurrentProcessId")||GetLastError()!=6)ExitProcess(209);
    ExitProcess(RESULT+pid);
}
