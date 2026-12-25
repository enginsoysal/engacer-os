/* A permission probe run only in a disposable guest. */
#define IMPORT __declspec(dllimport)
typedef unsigned DWORD;
typedef void *HANDLE;
IMPORT int CreateProcessA(const char *,char *,void *,void *,int,DWORD,void *,const char *,void *,void *);
IMPORT HANDLE CreateFileA(const char *,DWORD,DWORD,void *,DWORD,DWORD,HANDLE);
IMPORT DWORD GetLastError(void);
IMPORT HANDLE GetStdHandle(DWORD);
IMPORT int WriteFile(HANDLE,const void *,DWORD,DWORD *,void *);
IMPORT __declspec(noreturn) void ExitProcess(DWORD);
void entry(void) {
    unsigned long long startup[13]={104},pid[3]={0};
    char command[]="signal.exe";
    char out[]="x/x";
    HANDLE file=CreateFileA("permission.tmp",0x40000000,0,0,1,128,0);
    out[0]=file==(HANDLE)-1?(GetLastError()==5?'5':'?'):'!';
    int ok=CreateProcessA(0,command,0,0,0,0,0,0,startup,pid);
    out[2]=ok?'!':(GetLastError()==5?'5':'?');
    DWORD written=0;
    if(!WriteFile(GetStdHandle((DWORD)-11),out,3,&written,0)||written!=3)ExitProcess(81);
    ExitProcess(out[0]=='5'&&out[2]=='5'?0:82);
}
