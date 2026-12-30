/* Freestanding Windows caller. COMCTL32 InitCommonControls is linked by ordinal only. */
typedef unsigned U;typedef __UINTPTR_TYPE__ H;typedef unsigned short W;typedef unsigned char B;
#define API __declspec(dllimport) __stdcall
#define DOC L"C:\\Users\\Owner\\Documents\\"
#define PROGRESS L"msctls_progress32"
#define UNKNOWN L"ProgressClassAbsentQA"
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
API void Sleep(U);
API void InitCommonControls(void);
typedef struct {U style;H proc;int clsExtra,winExtra;H instance,icon,cursor,background;const W *menu,*name;} Class;
_Static_assert(sizeof(Class)==(sizeof(H)==4?40:72),"WNDCLASSW");
typedef U (__stdcall *Init)(U*);
typedef U (__stdcall *Info)(H,const W*,Class*);
typedef H (__stdcall *Create)(U,const W*,const W*,U,int,int,int,int,H,H,H,void*);
typedef U (__stdcall *Window)(H);
typedef H (__stdcall *Send)(H,U,H,H);

typedef U (__stdcall *Getter)(void);
typedef U (__stdcall *Setter)(U);
typedef struct {H process,thread;U pid,tid;} PI;
typedef U (__stdcall *Spawn)(const W*,W*,void*,void*,U,U,void*,const W*,void*,PI*);
API U WaitForSingleObject(H,U);
API U GetExitCodeProcess(H,U*);
API U GetModuleFileNameW(H,W*,U);
static B seed[128];

typedef U (__stdcall *Terminate)(H,U);
typedef U (__stdcall *Duplicate)(H,H,H,H*,U,U,U);
#define SELF ((H)-1)
static const W *const ready[]={DOC L"life0.dat",DOC L"life1.dat",DOC L"life2.dat",DOC L"life3.dat",DOC L"life4.dat",DOC L"life5.dat"};
#if CHILD
static const W *const late[]={DOC L"late0.dat",DOC L"late1.dat",DOC L"late2.dat",DOC L"late3.dat",DOC L"late4.dat",DOC L"late5.dat"};
#endif
static U out[128];
#if !CHILD
static U startup[26];
static W cmd[512],app[400];
#endif
static U *volatile anchor=out;
void entry(void){
 U n=0;
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);
 H k32=LoadLibraryA("KERNEL32.dll");
 Terminate stop=(Terminate)GetProcAddress(k32,"TerminateProcess");
 Duplicate dup=(Duplicate)GetProcAddress(k32,"DuplicateHandle");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 InitCommonControls();
 if(!stop||!dup)ExitProcess(82);
#if CHILD
 U i;
 for(i=0;i<6;i++){f=CreateFileW(ready[i],0x40000000,0,0,1,0,0);if(f!=(H)-1)break;}
 if(i>=6)ExitProcess(84);
 out[2]=i;out[3]=seed[30+i];
 if(!WriteFile(f,out,16,&n,0)||n!=16||!CloseHandle(f))ExitProcess(83);
 if(i%3==1){
    H twin=0;
    if(!dup(SELF,SELF,SELF,&twin,0,0,2))ExitProcess(86);
    stop(twin,0x41300000u+seed[30+i]);
 }else Sleep(8000);
 f=CreateFileW(late[i],0x40000000,0,0,1,0,0);
 if(!WriteFile(f,seed+i,64,&n,0)||n!=64||!CloseHandle(f))ExitProcess(87);
 ExitProcess(0x26120000u+seed[i]);
#else
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);U fresh=old!=(H)-1;if(fresh)CloseHandle(old);
 out[2]=fresh;
 Spawn spawn=(Spawn)GetProcAddress(k32,"CreateProcessW");
 out[3]=!!spawn;out[4]=GetProcAddress(k32,"TerminateProcessW")==0;out[5]=GetLastError();
 if(!spawn)goto report;
 SetLastError(0);out[6]=stop((H)0x77773004,24);out[7]=GetLastError();
 H self=0;out[8]=dup(SELF,SELF,SELF,&self,0x100000u,0,0);
 if(!out[8])goto report;
 SetLastError(0);out[9]=stop(self,25);out[10]=GetLastError();out[11]=CloseHandle(self);
 U at=GetModuleFileNameW(0,app,400);if(at>=360)goto report;
 while(at&&app[at-1]!='\\')at--;
 if(!at)goto report;
 const W *name=L"child.exe";while(*name)app[at++]=*name++;app[at]=0;
 startup[0]=sizeof(H)==4?68:104;
 for(U i=0;i<3;i++){
    cmd[0]='"';for(U j=0;j<at;j++)cmd[j+1]=app[j];cmd[at+1]='"';cmd[at+2]=0;
    PI process;U *r=out+16+i*36;U j=i+3*fresh;
    SetLastError(0);r[0]=spawn(app,cmd,0,0,0,0,0,0,startup,&process);
    if(!r[0]){r[1]=GetLastError();goto report;}
    r[2]=process.pid;r[3]=!!process.thread;r[4]=!!process.process;
    for(U t=0;t<500;t++){
       H h=CreateFileW(ready[j],0x80000000,1,0,3,0,0);
       if(h!=(H)-1){U ok=ReadFile(h,r+5,16,&n,0)&&n==16;CloseHandle(h);if(ok)break;}
       Sleep(20);
    }
    if(i!=1){
       H low=0;r[9]=dup(SELF,process.process,SELF,&low,0x100000,0,0);
       if(!r[9])goto report;
       SetLastError(0);r[10]=stop(low,44);r[11]=GetLastError();
       r[12]=WaitForSingleObject(low,0);r[13]=CloseHandle(low);
       r[14]=GetExitCodeProcess(process.process,r+15);
       if(i==0){SetLastError(0);r[16]=stop(process.process,0x14300000u+seed[30+j]);if(!r[16])r[17]=GetLastError();}
    }
    r[18]=WaitForSingleObject(process.process,90000);
    r[19]=GetExitCodeProcess(process.process,r+20);
    SetLastError(0);r[21]=stop(process.process,43);r[22]=GetLastError();
    r[23]=GetExitCodeProcess(process.process,r+24);
    r[25]=CloseHandle(process.thread);r[26]=CloseHandle(process.process);
    SetLastError(0);r[27]=stop(process.process,47);r[28]=GetLastError();
 }
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
#endif
}
