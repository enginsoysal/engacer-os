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


typedef U (__stdcall *Getter)(const W*,W*,U);
typedef U (__stdcall *Ansi)(const char*,B*,U);
typedef U (__stdcall *Setter)(const W*,const W*);
typedef struct {H process,thread;U pid,tid;} PI;
typedef U (__stdcall *Spawn)(const W*,W*,void*,void*,U,U,void*,const W*,void*,PI*);
API U WaitForSingleObject(H,U);
API U GetExitCodeProcess(H,U*);
API U GetModuleFileNameW(H,W*,U);
static B seed[128];

static U out[512];
static U *volatile anchor=out;
static W value[]=L"Case-XXXX-\u00e9-\u03a9-\U00010428-Fin";
static W key[]=L"Qa_Ev36",mixed[]=L"qA_eV36";
static W plain[]=L"Num-XXXX";
static W phrase[]=L"[%QA_Ev36%]-%QaMissing36%-%Qa_Plain36%";
static W buf[64];static B ansi[16];
static void readback(U at,Getter fn,const W *name,U cap){
 for(U i=0;i<64;i++)buf[i]=0x6acd;
 SetLastError(0);out[at]=fn(name,buf+1,cap);out[at+1]=GetLastError();
 for(U i=0;i<32;i++)out[at+2+i]=(U)buf[i*2]|((U)buf[i*2+1]<<16);
}
#if CHILD
static const W *const paths[]={DOC L"env0.bin",DOC L"env1.bin"};
#else
static U startup[26];
static W cmd[512],app[400];
#endif
void entry(void){
 U n=0;
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);
 H k32=LoadLibraryA("KERNEL32.dll");

 Getter get=(Getter)GetProcAddress(k32,"GetEnvironmentVariableW");
 Getter expand=(Getter)GetProcAddress(k32,"ExpandEnvironmentStringsW");
 Ansi narrow=(Ansi)GetProcAddress(k32,"GetEnvironmentVariableA");
 Setter set=(Setter)GetProcAddress(k32,"SetEnvironmentVariableW");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 InitCommonControls();
 if(!get||!set||!expand||!narrow)ExitProcess(82);
#if CHILD
 U fresh;
 for(fresh=0;fresh<2;fresh++){f=CreateFileW(paths[fresh],0x40000000,0,0,1,0,0);if(f!=(H)-1)break;}
 if(fresh>=2)ExitProcess(84);
#else
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);U fresh=old!=(H)-1;if(fresh)CloseHandle(old);
#endif
 out[2]=fresh;
 for(U i=0;i<4;i++){value[5+i]='A'+seed[16*fresh+i]%26;plain[4+i]='0'+seed[16*fresh+4+i]%10;}
#if !CHILD
 readback(64,get,mixed,60);readback(438,get,L"qa_PLAIN36",60);
 out[3]=set(key,L"a");out[4]=set(mixed,value);out[5]=set(L"Qa_Plain36",plain);
 readback(98,get,key,2);
 readback(132,expand,phrase,5);
 out[6]=get(mixed,0,0);out[7]=expand(phrase,0,0);
#endif
 readback(166,get,key,62);
 readback(200,expand,phrase,62);
 for(U i=0;i<16;i++)ansi[i]=0xb7;
 out[8]=narrow("QA_plain36",ansi+1,14);
 for(U i=0;i<16;i++)out[9+i]=ansi[i];
#if CHILD
 out[25]=set(mixed,L"child");readback(234,get,key,62);
 out[26]=set(key,0);readback(268,get,mixed,62);
 out[27]=set(L"qa_plain36",L"CHILD");
 out[28]=48+seed[30+fresh]%32;
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 ExitProcess(out[28]);
#else
 Spawn spawn=(Spawn)GetProcAddress(k32,"CreateProcessW");
 out[25]=!!spawn;out[26]=GetProcAddress(k32,"DefinitelyAbsentQA")==0;out[27]=GetLastError();
 if(!spawn)goto report;
 U at=GetModuleFileNameW(0,app,400);if(at>=360)goto report;
 while(at&&app[at-1]!='\\')at--;
 if(!at)goto report;
 const W *name=L"child.exe";while(*name)app[at++]=*name++;app[at]=0;
 startup[0]=sizeof(H)==4?68:104;

 cmd[0]='"';for(U j=0;j<at;j++)cmd[j+1]=app[j];cmd[at+1]='"';cmd[at+2]=0;
 PI process;
 SetLastError(0);out[28]=spawn(app,cmd,0,0,0,0,0,0,startup,&process);
 if(!out[28]){out[29]=GetLastError();goto report;}
 out[30]=process.pid;out[31]=!!process.thread;out[32]=!!process.process;
 out[33]=WaitForSingleObject(process.process,90000);
 out[34]=GetExitCodeProcess(process.process,out+35);
 out[36]=CloseHandle(process.thread);out[37]=CloseHandle(process.process);
 readback(234,get,mixed,62);readback(268,expand,phrase,62);
 out[38]=set(key,L"Y");readback(302,get,mixed,62);
 out[39]=set(key,L"");readback(336,get,mixed,62);
 out[40]=set(mixed,0);readback(370,get,key,62);
 SetLastError(0);out[41]=set(L"Bad=Name",L"X");out[42]=GetLastError();
 SetLastError(0);out[43]=set(L"",L"X");out[44]=GetLastError();
 readback(404,expand,phrase,62);
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
#endif
}
