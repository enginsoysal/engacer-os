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
typedef struct {H process,thread;U pid,tid;} PI;
typedef U (__stdcall *Spawn)(const char*,char*,void*,void*,U,U,void*,const char*,void*,PI*);
API H CreateEventW(void*,U,U,const W*);
API U WaitForMultipleObjects(U,H*,U,U);
API U WaitForSingleObject(H,U);
API U GetExitCodeProcess(H,U*);
API U GetModuleFileNameA(H,char*,U);
static U out[160];
static U* volatile anchor=out;
static B input[128];
static char cmd[256],app[128];
static U startup[26];
static PI pi;
static U append(char*to,U j,const char*f){while(*f)to[j++]=*f++;to[j]=0;return j;}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("KERNEL32.DLL");out[2]=!!dll;









 Spawn spawn=(Spawn)GetProcAddress(dll,"CreateProcessA");
 out[3]=!!spawn;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"MissingSpawn296");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 startup[0]=sizeof(H)==4?68:104;
 U at=GetModuleFileNameA(0,app,128);
 if(at>=105)goto done;
 while(at&&app[at-1]!='\\')at--;
 if(!at)goto done;
 append(app,at,"vanished.exe");
 SetLastError(0);out[8]=spawn(app,0,0,0,0,0,0,0,startup,&pi);
 out[9]=GetLastError();out[10]=!!pi.process||!!pi.thread||!!pi.pid;

 append(app,at,"setup.exe");
 cmd[0]='"';
 U end=append(cmd,1,app);
 append(cmd,end,"\"");
 SetLastError(0);out[11]=spawn(app,cmd,0,0,0,0,0,0,startup,&pi);
 out[12]=GetLastError();out[13]=pi.pid;out[14]=pi.tid;
 if(out[11]){
    out[48]=WaitForSingleObject(pi.process,8000);
    out[49]=GetExitCodeProcess(pi.process,out+50);
    out[51]=CloseHandle(pi.thread);out[52]=CloseHandle(pi.process);
 }
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
