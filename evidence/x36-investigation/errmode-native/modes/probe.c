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
#if CHILD
static U out[16];
static const W *const paths[]={DOC L"mode0.bin",DOC L"mode1.bin",DOC L"mode2.bin",DOC L"mode3.bin"};
#else
static U out[64];
static U startup[26];
static W cmd[512],app[400];
#endif
static U *volatile anchor=out;
void entry(void){
 U n=0;
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);
 H k32=LoadLibraryA("KERNEL32.dll");
 Getter get=(Getter)GetProcAddress(k32,"GetErrorMode");
 Setter set=(Setter)GetProcAddress(k32,"SetErrorMode");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 InitCommonControls();
 if(!get||!set)ExitProcess(82);
 out[3]=get();
#if CHILD
 U i;
 for(i=0;i<4;i++){f=CreateFileW(paths[i],0x40000000,0,0,1,0,0);if(f!=(H)-1)break;}
 if(i>=4)ExitProcess(84);
 out[2]=i;out[4]=set(2|4);out[5]=get();out[6]=set(0x8000);out[7]=get();
 out[8]=set(1);out[9]=get();out[10]=seed[30+i];out[11]=48+seed[30+i]%32;
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 ExitProcess(out[11]);
#else
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);U fresh=old!=(H)-1;if(fresh)CloseHandle(old);
 out[2]=fresh;
 Spawn spawn=(Spawn)GetProcAddress(k32,"CreateProcessW");
 out[4]=!!spawn;out[5]=GetProcAddress(k32,"DefinitelyAbsentQA")==0;out[6]=GetLastError();
 if(!spawn)goto report;
 static const U modes[]={1,2,0x8000,4,0x8007,0,3};
 for(U i=0;i<7;i++){out[7+2*i]=set(modes[i]);out[8+2*i]=get();}
 U active=0x8000u|1u|((seed[fresh]&1u)<<1);
 out[21]=set(active);out[22]=get();
 U at=GetModuleFileNameW(0,app,400);if(at>=360)goto report;
 while(at&&app[at-1]!='\\')at--;
 if(!at)goto report;
 const W *name=L"child.exe";while(*name)app[at++]=*name++;app[at]=0;
 startup[0]=sizeof(H)==4?68:104;
 for(U i=0;i<2;i++){
    cmd[0]='"';for(U j=0;j<at;j++)cmd[j+1]=app[j];cmd[at+1]='"';cmd[at+2]=0;
    PI process;U *r=out+23+i*12;
    SetLastError(0);r[0]=spawn(app,cmd,0,0,0,i?0x04000000u:0,0,0,startup,&process);
    if(!r[0]){r[1]=GetLastError();goto report;}
    r[2]=process.pid;r[3]=!!process.thread;r[4]=!!process.process;
    r[5]=WaitForSingleObject(process.process,90000);
    r[6]=GetExitCodeProcess(process.process,r+7);
    r[8]=CloseHandle(process.thread);r[9]=CloseHandle(process.process);
    r[10]=get();
 }
 out[47]=get();SetLastError(0);out[48]=set(0x80000000);out[49]=GetLastError();out[50]=get();
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
#endif
}
