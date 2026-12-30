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

typedef struct {H window;U id;H wp,lp;U time;int x,y;} Message;
_Static_assert(sizeof(Message)==(sizeof(H)==4?28:48),"message");
typedef U (__stdcall *Post)(H,U,H,H);
typedef U (__stdcall *Peek)(Message*,H,U,U,U);
typedef H (__stdcall *Dispatch)(const Message*);
typedef void (__stdcall *Quit)(int);
typedef int (__stdcall *Get)(Message*,H,U,U);
typedef U (__stdcall *Pos)(void);

typedef U (__stdcall *Translate)(const Message*);
static U out[96];static U *volatile anchor=out;static B seed[128];
typedef struct {H process,thread;U pid,tid;} PI;
typedef U (__stdcall *Spawn)(const W*,W*,void*,void*,U,U,void*,const W*,void*,PI*);
API U WaitForSingleObject(H,U);
API U GetExitCodeProcess(H,U*);

API U GetModuleFileNameW(H,W*,U);
typedef H (__stdcall *Timer)(H,H,U,H);
typedef U (__stdcall *Kill)(H,H);
typedef U (__stdcall *Idle)(H,U);
static U mark(const W* name){
 H h=CreateFileW(name,0x40000000,0,0,1,0,0);
 return h!=(H)-1&&CloseHandle(h);
}
static U seen(const W* name){
 for(U i=0;i<400;i++){
    H h=CreateFileW(name,0x80000000,1,0,3,0,0);
    if(h!=(H)-1)return CloseHandle(h);
    Sleep(75);
 }
 return 0;
}
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);

 H user=LoadLibraryA("USER32.dll");
 InitCommonControls();
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(user,"DefinitelyAbsentQA")==0;out[4]=GetLastError();

 const W *ready=fresh?DOC L"ReadyB":DOC L"ReadyA",*go=fresh?DOC L"AllowB":DOC L"AllowA",*awake=fresh?DOC L"WokeB":DOC L"WokeA",*ack=fresh?DOC L"FinishB":DOC L"FinishA";
#if CHILD
 Post post=(Post)GetProcAddress(user,"PostMessageW");
 Peek peek=(Peek)GetProcAddress(user,"PeekMessageW");
 Get get=(Get)GetProcAddress(user,"GetMessageW");
 Timer set=(Timer)GetProcAddress(user,"SetTimer");
 Kill kill=(Kill)GetProcAddress(user,"KillTimer");
 if(!post||!peek||!get||!set||!kill)ExitProcess(71);
 Message m;
 if(!post(0,0x8003,seed[1],0)||!peek(&m,0,0x8003,0x8003,1)||m.wp!=seed[1])ExitProcess(72);
 if(!mark(ready)||!seen(go))ExitProcess(73);
 H timer=set(0,0,2000,0);
 if(!timer||get(&m,(H)-1,0x113,0x113)!=1||m.id!=0x113||m.wp!=timer||!kill(0,timer))ExitProcess(74);
 if(!mark(awake)||!seen(ack))ExitProcess(75);
 ExitProcess(1024+seed[2+fresh]);
#else
 static U startup[26]; static W app[400],cmd[512];
 Idle wait=(Idle)GetProcAddress(user,"WaitForInputIdle");
 if(!wait)goto report;
 H k32=LoadLibraryA("KERNEL32.dll");
 Spawn spawn=(Spawn)GetProcAddress(k32,"CreateProcessW");
 U at=GetModuleFileNameW(0,app,400);if(at>=360||!spawn)goto report;
 while(at&&app[at-1]!='\\')at--;
 if(!at)goto report;
 const W *name=L"child.exe";while(*name)app[at++]=*name++;app[at]=0;
 startup[0]=sizeof(H)==4?68:104;
 cmd[0]='"';for(U j=0;j<at;j++)cmd[j+1]=app[j];cmd[at+1]='"';cmd[at+2]=0;
 PI process;
 SetLastError(0);out[60]=spawn(app,cmd,0,0,0,0,0,0,startup,&process);
 if(!out[60]){out[61]=GetLastError();goto report;}
 out[62]=process.pid;out[63]=!!process.thread;out[64]=!!process.process;

 out[5]=!!seen(ready);
 if(out[5]){
   out[6]=wait(process.process,100);
   out[7]=!!mark(go);
   out[8]=wait(process.process,20000);
   out[9]=!!seen(awake);
   out[10]=wait(process.process,0);
   out[11]=!!mark(ack);
 }
 out[65]=WaitForSingleObject(process.process,90000);
 out[66]=GetExitCodeProcess(process.process,out+67);
 out[68]=CloseHandle(process.thread);out[69]=CloseHandle(process.process);

 SetLastError(0);out[12]=wait(process.process,0);out[13]=GetLastError();
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
#endif
}
