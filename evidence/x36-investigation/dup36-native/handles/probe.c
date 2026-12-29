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

typedef U (__stdcall *Wow)(H,U*);
typedef U (__stdcall *Wow2)(H,W*,W*);
typedef H (__stdcall *Open)(U,U,U);
static U out[304];static U *volatile anchor=out;static B seed[128];
static Wow query;static Wow2 pair;
static void check(H h,U *r){
 U v=0x4654b937,v1=0x129daacc,v2=0xabcdaabb;
 SetLastError(0);r[0]=query(h,&v);r[1]=r[0]?0:GetLastError();r[2]=v;
 SetLastError(0);r[3]=pair(h,(W*)&v1,(W*)&v2);r[4]=r[3]?0:GetLastError();r[5]=v1;r[6]=v2;
 v1=0x77777777;SetLastError(0);r[7]=pair(h,(W*)&v1,0);r[8]=r[7]?0:GetLastError();r[9]=v1;
}
#if !CHILD
typedef U (__stdcall *Duplicate)(H,H,H,H*,U,U,U);
typedef U (__stdcall *Pipe)(H*,H*,void*,U);
static Duplicate dup;
#define SELF ((H)-1)
static H copy(U i,H source,U mask,U flags,U inherit,H target){
 H x=(H)0x77777777;SetLastError(0);
 out[i]=dup(SELF,source,target,&x,mask,inherit,flags);
 out[i+1]=out[i]?0:GetLastError();out[i+2]=!!x;
 return x;
}
static U startup[26]; static W app[400],cmd[512];
#endif
void entry(void){
 U n=0;
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);
 H k32=LoadLibraryA("KERNEL32.dll");
 query=(Wow)GetProcAddress(k32,"IsWow64Process");pair=(Wow2)GetProcAddress(k32,"IsWow64Process2");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 InitCommonControls();
 if(!query||!pair)ExitProcess(82);
 check((H)-1,out+10);
#if CHILD
 if(out[10]!=1 || out[12]!=(sizeof(H)==4) || out[13]!=1 || out[15]!=(sizeof(H)==4?0x129d014c:0x129d0000) || out[16]!=0xabcd8664)ExitProcess(83);
 Sleep(750);
 ExitProcess((sizeof(H)==4?32:64)+seed[sizeof(H)]%24);
#else
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);U fresh=old!=(H)-1;if(fresh)CloseHandle(old);
 out[2]=fresh;
 out[3]=GetProcAddress(k32,"IsWow64ProcessW")==0;out[4]=GetLastError();
 out[5]=GetProcAddress(k32,"IsWow64Process2W")==0;out[6]=GetLastError();
 check((H)0x77773004,out+20);
 out[30]=query((H)-1,0);out[31]=GetLastError();
 out[34]=0x11223344;out[32]=pair((H)-1,0,(W*)(out+34));out[33]=GetLastError();
 dup=(Duplicate)GetProcAddress(k32,"DuplicateHandle");
 Pipe pipe=(Pipe)GetProcAddress(k32,"CreatePipe");
 if(!dup||!pipe)goto report;
 Open open=(Open)GetProcAddress(k32,"OpenProcess");
 H sy=open?open(0x100000,0,out[1]):0;out[35]=!!sy;
 if(sy){check(sy,out+40);out[36]=CloseHandle(sy);}
 H lim=open?open(0x1000,0,out[1]):0;out[37]=!!lim;
 if(lim){check(lim,out+50);out[38]=CloseHandle(lim);}
 out[100]=!!open;out[101]=!!dup;
 if(sizeof(H)==4){out[102]=(U)(H)open;out[103]=(U)(H)dup;}
 H full=copy(104,SELF,0,2,0,SELF);check(full,out+107);
 H low=copy(117,full,0x100000,0,0,SELF);check(low,out+120);
 copy(130,low,0x1000,0,0,SELF);
 copy(133,low,0,2,1,SELF);
 H twin=copy(136,low,0,3,0,SELF);check(low,out+139);check(twin,out+149);
 copy(159,low,0,2,0,SELF);
 out[162]=CloseHandle(full);out[163]=CloseHandle(twin);
 H rd=0,wr=0;
 out[164]=pipe(&rd,&wr,0,0);if(!out[164]){out[165]=GetLastError();goto report;}
 H no=copy(166,rd,0,0,0,SELF);H rd2=copy(169,rd,0,2,0,SELF);
 copy(172,no,0x80000000u,0,0,SELF);copy(175,rd,0x40000000u,0,0,SELF);
 out[178]=CloseHandle(rd);
 out[179]=WriteFile(wr,seed+fresh*32,32,&n,0);out[180]=n;
 B c=88;n=0;
 out[181]=ReadFile(no,&c,1,&n,0);out[182]=GetLastError();out[183]=c;
 out[184]=ReadFile(rd2,out+188,32,&n,0);out[185]=n;
 out[196]=CloseHandle(no);out[197]=CloseHandle(rd2);out[198]=CloseHandle(wr);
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
 check(process.process,out+70);
 H direct=open(0x101000,0,process.pid);
 out[200]=!!direct;out[201]=direct?0:GetLastError();
 check(direct,out+202);copy(212,direct,0,2,0,process.process);
 H limited=copy(215,direct,0x1000,1,0,SELF);
 check(limited,out+218);check(direct,out+228);
 copy(238,limited,0x100000,0,0,SELF);
 H same=copy(241,limited,0,2,0,SELF);out[244]=CloseHandle(limited);check(same,out+245);
 out[255]=CloseHandle(same);
 H pass=copy(256,process.process,0x100000,0,0,SELF);check(pass,out+259);
 out[269]=WaitForSingleObject(pass,90000);out[270]=CloseHandle(pass);
 H disposable=copy(271,SELF,0x100000,0,0,SELF);
 copy(274,disposable,0x1000,1,0,SELF);check(disposable,out+277);
 out[65]=WaitForSingleObject(process.process,90000);
 out[66]=GetExitCodeProcess(process.process,out+67);
 out[68]=CloseHandle(process.thread);out[69]=CloseHandle(process.process);
 check(process.process,out+80);
 check((H)-1,out+90);
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
#endif
}
