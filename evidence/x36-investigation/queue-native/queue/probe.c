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
static U out[100];static U *volatile anchor=out;static B seed[128];
static U good[]={8,32};
static Class wc;
static struct {H guard;Message m;H after;} box;
static U packed(void){return ((U)box.m.x&65535u)|((U)box.m.y<<16);}
static void readback(U i,H owner,U msg,H w,H l){
 out[i]=box.m.window==owner;out[i+1]=box.m.id==msg;out[i+2]=box.m.wp==w;out[i+3]=box.m.lp==l;
 out[i+4]=box.guard==0x49ab38ef&&box.after==0xbea36c77;
}
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);
 H controls=LoadLibraryA("COMCTL32.dll"),user=LoadLibraryA("USER32.dll");
 Init init=(Init)GetProcAddress(controls,"InitCommonControlsEx");
 Info info=(Info)GetProcAddress(user,"GetClassInfoW");
 Create create=(Create)GetProcAddress(user,"CreateWindowExW");
 Send send=(Send)GetProcAddress(user,"SendMessageW");
 Window destroy=(Window)GetProcAddress(user,"DestroyWindow");
#if defined(_WIN64)
 Window update=(Window)GetProcAddress(user,"UpdateWindow");
 if(!update)ExitProcess(85);
#endif
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(controls,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!init;out[6]=!!info;out[7]=!!create;out[8]=!!send;out[9]=!!destroy;

 Post post=(Post)GetProcAddress(user,"PostMessageW");
 Peek peek=(Peek)GetProcAddress(user,"PeekMessageW");
 Dispatch dispatch=(Dispatch)GetProcAddress(user,"DispatchMessageW");
 Quit quit=(Quit)GetProcAddress(user,"PostQuitMessage");
 Get get=(Get)GetProcAddress(user,"GetMessageW");
 Pos pos=(Pos)GetProcAddress(user,"GetMessagePos");
 out[10]=!!post;out[11]=!!peek;out[12]=!!dispatch;out[13]=!!quit;out[14]=!!get;out[15]=!!pos;
 for(U i=5;i<=15;i++)if(!out[i])goto report;
 InitCommonControls();out[16]=init(good);out[17]=info(0,PROGRESS,&wc);
 H h=create(0,PROGRESS,L"Independent queue",0x10000000,166,114,414,256,0,0,0,0);
 H other=create(0,PROGRESS,L"Second",0,534,310,359,242,0,0,0,0);
 out[18]=!!h;out[19]=!!other;out[20]=h!=other;if(!h||!other)goto report;
 U a=fresh?70+seed[0]%13:24,b=fresh?18+seed[1]%12:76;
 H wp=(H)0x98b1c22fdea60000ULL|seed[5+fresh],lp=(H)0x34ce54e1e9ab01b2ULL;
 U key=0x8007;
 Message *m=&box.m;box.guard=0x49ab38ef;box.after=0xbea36c77;
 out[21]=(U)send(h,0x402,a,0);out[22]=(U)send(h,0x408,0,0);
#if defined(_WIN64)
 out[23]=update(h);
#endif
 out[24]=post(other,0x402,12,0);
 out[25]=post(h,key,wp,lp);
 out[26]=post(h,0x402,b,0);
 SetLastError(0);out[27]=peek(m,h,key,key,2);out[28]=GetLastError();
 out[29]=peek(m,other,key,key,0);
 out[30]=peek(m,h,0x402,0x402,0);readback(31,h,0x402,b,0);
 U stamp=m->time,pt=packed();
 out[36]=peek(m,h,0x402,0x402,0);readback(37,h,0x402,b,0);
 out[42]=stamp==m->time&&pt==packed();
 out[43]=peek(m,h,key,key,1);readback(44,h,key,wp,lp);
 out[49]=pos()==packed();out[50]=peek(m,h,key,key,0);
 out[51]=peek(m,other,0x402,0x402,1);readback(52,other,0x402,12,0);
 out[57]=pos()==packed();out[58]=(U)send(other,0x408,0,0);
 if(!out[30]||!out[36]||!out[51])goto report;
 out[59]=(U)get(m,h,0x402,0x402);readback(60,h,0x402,b,0);
 out[65]=pos()==packed();out[66]=stamp==m->time&&pt==packed();out[67]=pt;
 out[68]=(U)send(h,0x408,0,0);
 Sleep(4200);
 out[69]=(U)dispatch(m);out[70]=(U)send(h,0x408,0,0);
#if defined(_WIN64)
 out[71]=update(h);
#endif
 out[72]=peek(m,h,0x402,0x402,0);
 Sleep(4600);
 out[73]=destroy(other);
 SetLastError(0);out[74]=post(other,key,1,2);out[75]=GetLastError();
 SetLastError(0);out[76]=peek(m,other,key,key,0);out[77]=GetLastError();
 SetLastError(0);out[78]=(U)get(m,other,key,key);out[79]=GetLastError();
 out[80]=destroy(h);
 U code=91+seed[9+fresh];
 quit(code);
 out[81]=peek(m,0,0x402,0x402,0);readback(82,0,18,code,0);
 if(out[81]){out[87]=(U)get(m,0,0x402,0x402);readback(88,0,18,code,0);}
 out[93]=peek(m,0,18,18,0);
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
