/* Test only documented x86 call conventions and visible critical-section state. */
typedef unsigned U;
typedef void *H;
#define API __declspec(dllimport) __stdcall
API H LoadLibraryA(const char*);
API H GetProcAddress(H,const char*);
__declspec(noreturn) API void ExitProcess(U);
typedef void (__stdcall *Proc)(volatile U *);
typedef int (__stdcall *TryProc)(volatile U *);
static volatile U cs[6]={0x1234,0x4567,0x7890,0x9876,0x7654,0x4321};
void entry(void){
    H dll=LoadLibraryA("KERNEL32.DLL");
    if(!dll)ExitProcess(201);
    Proc init=(Proc)GetProcAddress(dll,"InitializeCriticalSection");
    Proc enter=(Proc)GetProcAddress(dll,"EnterCriticalSection");
    TryProc attempt=(TryProc)GetProcAddress(dll,"TryEnterCriticalSection");
    Proc leave=(Proc)GetProcAddress(dll,"LeaveCriticalSection");
    Proc dispose=(Proc)GetProcAddress(dll,"DeleteCriticalSection");
    if(!init||!enter||!attempt||!leave||!dispose)ExitProcess(202);
    init(cs);
    if(cs[2]!=0||cs[3]!=0)ExitProcess(203);
    enter(cs);
    U owner=cs[3];
    if(cs[2]!=1||!owner)ExitProcess(204);
    if(!attempt(cs))ExitProcess(205);
    if(cs[2]!=2||cs[3]!=owner)ExitProcess(206);
    leave(cs);
    if(cs[2]!=1||cs[3]!=owner)ExitProcess(207);
    leave(cs);
    if(cs[2]!=0||cs[3]!=0)ExitProcess(208);
#ifdef UNOWNED
    leave(cs);
    ExitProcess(209);
#else
    dispose(cs);
    ExitProcess(RESULT);
#endif
}
