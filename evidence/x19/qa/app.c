/* A console program distinct from the embedded helper. */
typedef unsigned DWORD;
__declspec(dllimport) char *GetCommandLineA(void);
__declspec(dllimport) void *GetStdHandle(DWORD);
__declspec(dllimport) int WriteFile(void *,const void *,DWORD,DWORD *,void *);
__declspec(dllimport) __declspec(noreturn) void ExitProcess(DWORD);
void entry(void) {
    char *text=GetCommandLineA();
    DWORD n=0,wrote=0;
    while(text[n])++n;
    int ok=WriteFile(GetStdHandle((DWORD)-11),text,n,&wrote,0);
    ExitProcess(ok&&wrote==n?0:1);
}
