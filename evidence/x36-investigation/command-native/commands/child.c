/* Freestanding caller with dynamic Windows ABI imports. */
typedef unsigned U;typedef __UINTPTR_TYPE__ H;typedef unsigned short W;
typedef unsigned char B;
#define API __declspec(dllimport) __stdcall
#define DOC L"C:\\Users\\Owner\\Documents\\"
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API U WriteFile(H,const void*,U,U*,void*);
API U ReadFile(H,void*,U,U*,void*);
API H CreateFileW(const W*,U,U,void*,U,U,H);
API U CloseHandle(H);
API H GetStdHandle(int);
API U GetLastError(void);
API void SetLastError(U);
API H LoadLibraryA(const char*);
API H GetProcAddress(H,const char*);
API U FreeLibrary(H);

API W* GetCommandLineW(void);
API char* GetCommandLineA(void);
API U GetCurrentDirectoryA(U,char*);
API U GetModuleFileNameA(H,char*,U);
static struct { U width,pid,n,m;char cwd[128],module[128],cmd[256],crt[256];W wide[256],wcrt[256];U flags[10];} r;
static W path[]=L"child0.bin";
void entry(void){
 char* line=GetCommandLineA(); U i=0;
 if(!line)ExitProcess(33);
 while(line[i]&&i<255){r.cmd[i]=line[i];i++;}
 if(!i||r.cmd[i-1]<'0'||r.cmd[i-1]>'3')ExitProcess(44);
 path[5]=r.cmd[i-1];
 r.width=8*sizeof(H);
 r.pid=GetCurrentProcessId();
 r.n=GetCurrentDirectoryA(128,r.cwd);
 r.m=GetModuleFileNameA(0,r.module,128);
 H dll=LoadLibraryA("msvcrt.dll");
 char* volatile *pa=(char* volatile *)GetProcAddress(dll,"_acmdln");
 W* volatile *pw=(W* volatile *)GetProcAddress(dll,"_wcmdln");
 W* wide=GetCommandLineW();
 r.flags[0]=!!pa&&!!pw&&!!wide&&!!*pa&&!!*pw;
 if(r.flags[0]){
    char *a=*pa;W *b=*pw;
    for(U q=0;q<255&&a[q];q++)r.crt[q]=a[q];
    for(U q=0;q<255&&b[q];q++)r.wcrt[q]=b[q];
    for(U q=0;q<255&&wide[q];q++)r.wide[q]=wide[q];
    r.flags[1]=(H)pa!=(H)pw;
    *pa="child changed";
    r.flags[2]=*pw==b;
    *pw=L"other";
    r.flags[3]=GetProcAddress(dll,"_acmdln")==(H)pa;
    r.flags[4]=GetProcAddress(dll,"_wcmdln")==(H)pw;
    r.flags[5]=*pa!=a&&(*pa)[0]=='c';
    r.flags[6]=*pw!=b&&(*pw)[0]=='o';
    r.flags[7]=GetCommandLineA()==line;
    r.flags[8]=GetCommandLineW()==wide;
    r.flags[9]=FreeLibrary(dll);
 }
 H file=CreateFileW(path,0x40000000,0,0,1,0,0);U n=0;
 if(!WriteFile(file,&r,sizeof r,&n,0)||n!=sizeof r||!CloseHandle(file))ExitProcess(66);
 ExitProcess(100+r.width+path[5]-'0');
}
