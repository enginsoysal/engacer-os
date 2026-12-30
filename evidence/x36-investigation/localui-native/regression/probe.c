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

typedef U (__stdcall *MsgWait)(U,H*,U,U,U);
typedef H (__stdcall *Event)(void*,U,U,const W*);
typedef U (__stdcall *Tick)(void);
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

 H k=LoadLibraryA("KERNEL32.dll");
 Event event=(Event)GetProcAddress(k,"CreateEventW");
 Window signal=(Window)GetProcAddress(k,"SetEvent"),reset=(Window)GetProcAddress(k,"ResetEvent");
 Tick tick=(Tick)GetProcAddress(k,"GetTickCount");
 Create create=(Create)GetProcAddress(user,"CreateWindowExW");
 Window destroy=(Window)GetProcAddress(user,"DestroyWindow");
 Send send=(Send)GetProcAddress(user,"SendMessageW");
 Window set=(Window)GetProcAddress(user,"SetForegroundWindow");
 Post post=(Post)GetProcAddress(user,"PostMessageW");
 Peek peek=(Peek)GetProcAddress(user,"PeekMessageW");
 MsgWait wait=(MsgWait)GetProcAddress(user,"MsgWaitForMultipleObjects");
 if(!create||!destroy||!send||!set||!post||!peek||!event||!signal||!reset||!tick||!wait)goto report;
 H h=create(0,PROGRESS,L"QA Wait",0x10000000,142,107,412,254,0,0,0,0);if(!h)goto report;
 out[5]=!!set(h);Sleep(900);
 H e=event(0,1,0,0);
 if(!e)goto report;
 U start=tick();out[6]=wait(1,&e,0,80,1);out[7]=tick()-start;
 out[8]=!!signal(e);out[9]=wait(1,&e,0,1000,1);out[10]=!!reset(e);
 out[11]=wait(1,&e,0,0,1);
 Message m;
 out[12]=!!post(h,0x8006,seed[fresh]+501,112);
 out[13]=wait(1,&e,0,2000,8);
 out[14]=!!peek(&m,h,0x8006,0x8006,1);
 if(out[14]){out[15]=m.wp;out[16]=m.lp;}
 send(h,0x402,60,0);
#ifdef _WIN64
 Window update=(Window)GetProcAddress(user,"UpdateWindow");
 if(!update||!update(h))ExitProcess(85);
#endif
 out[17]=wait(1,&e,0,50000,1);
 out[18]=!!peek(&m,h,0x100,0x100,1);if(out[18])out[19]=m.wp;
 out[20]=!!CloseHandle(e);
 SetLastError(0);out[21]=wait(1,&e,0,0,0);out[22]=GetLastError();
 SetLastError(0);out[23]=wait(1,0,0,0,0);out[24]=GetLastError();
 out[25]=!!destroy(h);
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
