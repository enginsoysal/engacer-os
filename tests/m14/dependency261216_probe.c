/* Exercise a declared dependency from a live PE LoadLibraryW call. */
typedef unsigned short WCHAR;
typedef unsigned long long HANDLE;

__declspec(dllimport) HANDLE LoadLibraryW(const WCHAR *);
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) HANDLE GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(HANDLE, const void *, unsigned, unsigned *, void *);
__declspec(dllimport) void Sleep(unsigned);
__declspec(dllimport) void ExitProcess(unsigned);

static void print(const char *text, unsigned length){
    unsigned written=0;
    if(!WriteFile(GetStdHandle((unsigned)-11),text,length,&written,0)||written!=length)
        ExitProcess(212);
}

void entry(void){
    static const char ready[]="M261216_BEFORE_LATE_LOAD\n";
    static const char loaded[]="M261216_LATE_LOAD_SUCCEEDED\n";
    print(ready,sizeof(ready)-1);
    Sleep(4000);
    HANDLE dll=LoadLibraryW(L"revision-late.dll");
    if(!dll)ExitProcess(GetLastError());
    print(loaded,sizeof(loaded)-1);
    ExitProcess(0);
}
