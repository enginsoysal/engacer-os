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

typedef W (__stdcall *Register)(Class*);
typedef U (__stdcall *Remove)(const W*,H);
typedef H (__stdcall *Observe)(int,H,H);
typedef H (__stdcall *Attach)(int,Observe,H,U);
typedef H (__stdcall *Next)(H,int,H,H);
typedef U (__stdcall *Tid)(void);
typedef struct {H lp,wp;U id;H h;} Pre;
typedef struct {H result;Pre input;} Ret;
_Static_assert(sizeof(Pre)==(sizeof(H)==4?16:32),"before");
_Static_assert(sizeof(Ret)==(sizeof(H)==4?20:40),"after");
#define PRIVATE 0x8046
static Next next;static Send def;static H own;static U enabled;
static Class wc;
static void record(U i){
 U j=out[40]++;
 if(j<54)out[41+j]=i;
}
static U our(H h,U m){return enabled&&h==own&&(m==PRIVATE||m==14);}
__declspec(dllexport) __attribute__((noinline)) H __stdcall localproc(H h,U msg,H w,H l){
 if(msg==129)return 1;
 if(msg==1)return 0;
 if(our(h,msg))record(3);
 if(msg==PRIVATE)return (w*7)^l;
 return def(h,msg,w,l);
}
__declspec(dllexport) __attribute__((noinline)) H __stdcall older(int code,H w,H l){
 const Pre *p=(const Pre*)l;
 if(!code&&our(p->h,p->id)){record(2);if(p->id==PRIVATE){out[25]=p->wp;out[26]=p->lp;}}
 return next(0,code,w,l);
}
__declspec(dllexport) __attribute__((noinline)) H __stdcall newer(int code,H w,H l){
 const Pre *p=(const Pre*)l;
 if(!code&&our(p->h,p->id))record(1);
 return next(0,code,w,l);
}
__declspec(dllexport) __attribute__((noinline)) H __stdcall after(int code,H w,H l){
 const Ret *p=(const Ret*)l;
 if(!code&&our(p->input.h,p->input.id)){record(4);if(p->input.id==PRIVATE)out[27]=p->result;else out[28]=p->result;}
 return next(0,code,w,l);
}
__declspec(dllexport) __attribute__((noinline)) H __stdcall dequeue(int code,H w,H l){
 const Message *p=(const Message*)l;
 if(!code&&our(p->window,p->id)){record(5+(U)w);out[29]=p->wp;}
 return next(0,code,w,l);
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

 H k32=LoadLibraryA("KERNEL32.dll");
 Tid tid=(Tid)GetProcAddress(k32,"GetCurrentThreadId");
 Register reg=(Register)GetProcAddress(user,"RegisterClassW");
 Remove remove=(Remove)GetProcAddress(user,"UnregisterClassW");
 def=(Send)GetProcAddress(user,"DefWindowProcW");
 Create create=(Create)GetProcAddress(user,"CreateWindowExW");
 Window destroy=(Window)GetProcAddress(user,"DestroyWindow");
 Send send=(Send)GetProcAddress(user,"SendMessageW");
 Post post=(Post)GetProcAddress(user,"PostMessageW");
 Peek peek=(Peek)GetProcAddress(user,"PeekMessageW");
 Attach attach=(Attach)GetProcAddress(user,"SetWindowsHookExW");
 Window detach=(Window)GetProcAddress(user,"UnhookWindowsHookEx");
 next=(Next)GetProcAddress(user,"CallNextHookEx");
 if(!create||!destroy||!send||!post||!peek||!attach||!detach||!next||!tid||!def||!reg||!remove)goto report;
 U thread=tid();
 wc.name=L"OwnWindowQA";wc.style=3;wc.proc=(H)localproc;
 if(!thread||!reg(&wc))goto report;
 own=create(0,wc.name,L"Local QA",0x10000000,142,107,412,254,0,0,0,0);if(!own)goto report;
 SetLastError(0);out[5]=!!attach(4,older,0,0);out[6]=GetLastError();
 SetLastError(0);out[7]=!!attach(4,older,0,thread^0x10000000);out[8]=GetLastError();
 SetLastError(0);out[9]=!!attach(499,older,0,thread);out[10]=GetLastError();
 SetLastError(0);out[11]=!!attach(4,0,0,thread);out[12]=GetLastError();
 SetLastError(0);out[13]=!!detach(0);out[14]=GetLastError();
 H a=attach(4,older,0,thread),b=attach(4,newer,0,thread),c=attach(12,after,0,thread),d=attach(3,dequeue,0,thread);
 out[15]=a&&b&&c&&d&&a!=b&&b!=c&&a!=c;
 if(!out[15])goto report;
 U x=seed[fresh]+1000,y=seed[2+fresh]+150;
 enabled=1;
 Pre test={y,x,PRIVATE,own};
 out[16]=(U)next(0,0,1,(H)&test);
 out[17]=out[40];
 out[18]=(U)send(own,14,0,0);
 out[19]=(U)send(own,PRIVATE,x,y);
 out[20]=!!detach(b);
 SetLastError(0);out[21]=!!detach(b);out[22]=GetLastError();
 out[23]=(U)send(own,PRIVATE,x,y);
 out[24]=!!post(own,PRIVATE,x+1,y);
 Message m;
 out[30]=!!peek(&m,own,PRIVATE,PRIVATE,0);
 out[31]=!!peek(&m,own,PRIVATE,PRIVATE,1);
 if(out[31])out[32]=m.wp;
 out[33]=!!detach(d);out[34]=!!detach(c);out[35]=!!detach(a);
 out[36]=(U)send(own,PRIVATE,x+2,y);
 out[37]=post(own,PRIVATE,x,y)&&peek(&m,own,PRIVATE,PRIVATE,1);
 enabled=0;
 out[38]=!!destroy(own);out[39]=!!remove(wc.name,0);
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
