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
static U out[144];static U *volatile anchor=out;static B seed[128];
static Translate tr;static Peek peek;static Post post;
static H h;
static void check(U j,U kind,U vk,U lp){
 U *r=out+16+j*12; Message m,q; B saved[sizeof(Message)];
 r[0]=!!post(h,kind,vk,lp);
 r[1]=!!peek(&m,h,kind,kind,1);
 if(!r[1])return;
 r[2]=m.window==h&&m.id==kind&&m.wp==vk&&m.lp==lp;
 for(U i=0;i<sizeof m;i++)saved[i]=((B*)&m)[i];
 r[3]=!!tr(&m);
 for(U i=0;i<sizeof m;i++)if(saved[i]!=((B*)&m)[i])r[4]++;
 r[5]=!!peek(&q,h,0x102,0x106,1);
 if(r[5]){
   r[6]=q.window==h;r[7]=q.id;r[8]=q.wp;r[9]=q.lp==lp;r[10]=q.x==m.x&&q.y==m.y;
 }
 r[11]=!!peek(&q,h,0x102,0x106,1);
}
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);

 H user=LoadLibraryA("USER32.dll");
 InitCommonControls();
 Create create=(Create)GetProcAddress(user,"CreateWindowExW");
 Window destroy=(Window)GetProcAddress(user,"DestroyWindow");
 Send send=(Send)GetProcAddress(user,"SendMessageW");
 Window set=(Window)GetProcAddress(user,"SetForegroundWindow");
 post=(Post)GetProcAddress(user,"PostMessageW");
 peek=(Peek)GetProcAddress(user,"PeekMessageW");
 tr=(Translate)GetProcAddress(user,"TranslateMessage");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(user,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 if(!create||!destroy||!send||!set||!post||!peek||!tr)goto report;
 h=create(0,PROGRESS,L"QA Translate",0x10000000,142,107,412,254,0,0,0,0);if(!h)goto report;
 out[5]=!!set(h);Sleep(900);
 SetLastError(0);out[6]=!!tr(0);out[7]=GetLastError();
 U k=fresh*4, l=0x1e0001+seed[k];
 check(0,0x100,'A'+seed[k+1]%26,l);
 check(1,0x100,'0'+seed[k+2]%10,l+1);
 check(2,0x104,'A'+seed[k+3]%26,l|0x20000000);
 check(3,0x101,'X',l+3);check(4,0x105,'K',l+4);
 check(5,0x100,0x25,l+5);check(6,0x100,0x0d,l+6);
 check(7,0x8006,78,l+7);
 send(h,0x402,60,0);
#ifdef _WIN64
 Window update=(Window)GetProcAddress(user,"UpdateWindow");
 if(!update||!update(h))ExitProcess(85);
#endif
 Message m;
 for(U i=0;i<500;i++){
    while(peek(&m,h,0x100,0x106,1)){
       if(m.id==0x100){out[112]++;out[113]=m.wp;out[114]+=!!tr(&m);}
       else if(m.id==0x102){out[115]++;out[116]=m.wp;}
       else if(m.id==0x101){out[117]++;out[118]=m.wp;}
       else out[119]++;
    }
    if(out[112]&&out[115]&&out[117])break;
    Sleep(90);
 }
 Sleep(900);
 while(peek(&m,h,0x100,0x106,1)){if(m.id==0x102)out[115]++;else out[120]++;}
 out[121]=destroy(h);m.window=h;m.id=0x100;m.wp='A';m.lp=1;
 SetLastError(0);out[122]=!!tr(&m);out[123]=GetLastError();
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
