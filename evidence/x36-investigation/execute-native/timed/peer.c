typedef unsigned U;typedef __UINTPTR_TYPE__ H;typedef unsigned short W;
#define API __declspec(dllimport) __stdcall
#define DOC L"C:\\Users\\Owner\\Documents\\"
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API U GetTickCount(void);
API U GetModuleFileNameW(H,W*,U);
API W* GetCommandLineW(void);
API U WriteFile(H,const void*,U,U*,void*);
API H CreateFileW(const W*,U,U,void*,U,U,H);
API U CloseHandle(H);
static struct {U pid,code;W path[260];W command[512];U enter,writing;} proof;
static W path[]=DOC L"peer0.bin";
void entry(void){
 proof.enter=GetTickCount();
 W *s=GetCommandLineW();U i=0,n=0;
 while(s[i]&&i<511){proof.command[i]=s[i];i++;}
 while(i&&s[i-1]!=' ')i--;
 if(s[i]!='q'||s[i+1]<'0'||s[i+1]>'3')ExitProcess(89);
 path[sizeof(path)/sizeof(W)-6]=s[i+1];
 proof.pid=GetCurrentProcessId();
 proof.code=0x3410+s[i+2]+s[i+1]*256;
 if(!GetModuleFileNameW(0,proof.path,260))ExitProcess(90);
 H f=CreateFileW(path,0x40000000,0,0,1,0,0);
 proof.writing=GetTickCount();
 if(!WriteFile(f,&proof,sizeof proof,&n,0)||n!=sizeof proof||!CloseHandle(f))ExitProcess(91);
 ExitProcess(proof.code);
}
