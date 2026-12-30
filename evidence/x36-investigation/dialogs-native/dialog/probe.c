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

typedef H (__stdcall *Getter)(void);
typedef H (__stdcall *Focus)(H);
typedef H (__stdcall *Dialog)(H,H,H,H,H);
typedef H (__stdcall *Item)(H,int);
typedef U (__stdcall *IsDlg)(H,Message*);
static volatile H buttons[3],dlg;
static Post post;static Peek peek;static Getter focus;static IsDlg process;
static volatile U step;
__declspec(dllexport) __attribute__((noinline)) H __stdcall receive(H h,U msg,H w,H l){
 if(msg==0x110){dlg=h;out[5]++;out[6]=l==seed[7]+133u;return 1;}
 if(msg==0x111){
   U *r=out+16+step*9;
   r[5]++;r[6]=(U)w;r[7]=!!l&&w<=2&&l==buttons[w];r[8]=h==dlg;
   return 1;
 }
 return 0;
}
static void check(U j,H dest,U msg,U key){
 step=j;U *r=out+16+j*9;Message m;
 r[0]=!!post(dest,msg,key,1);r[1]=!!peek(&m,dest,msg,msg,1);
 if(!r[1])return;
 r[2]=m.window==dest&&m.id==msg&&m.wp==key;
 r[3]=!!process(dlg,&m);
 H f=focus();r[4]=f==buttons[1]?1:f==buttons[2]?2:0;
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

 Dialog modeless=(Dialog)GetProcAddress(user,"CreateDialogParamW");
 Item item=(Item)GetProcAddress(user,"GetDlgItem");
 Window destroy=(Window)GetProcAddress(user,"DestroyWindow");
 Focus set=(Focus)GetProcAddress(user,"SetFocus");
 focus=(Getter)GetProcAddress(user,"GetFocus");
 process=(IsDlg)GetProcAddress(user,"IsDialogMessageW");
 post=(Post)GetProcAddress(user,"PostMessageW");
 peek=(Peek)GetProcAddress(user,"PeekMessageW");
 if(!modeless||!item||!destroy||!set||!focus||!process||!post||!peek)goto report;
 H h=modeless(0,217,0,(H)receive,133+seed[7]);out[7]=!!h&&h==dlg;
 if(!h)goto report;
 buttons[1]=item(h,1);buttons[2]=item(h,2);
 out[8]=buttons[1]&&buttons[2]&&buttons[1]!=buttons[2];
 Sleep(1300);set(buttons[1]);out[9]=focus()==buttons[1];
 check(0,buttons[1],0x100,9);check(1,buttons[2],0x100,9);
 check(2,buttons[1],0x100,13);check(3,buttons[1],0x100,27);
 check(4,buttons[1],0x101,13);check(5,buttons[1],0x100,0x44);
 out[10]=!!process(h,0);Sleep(1200);out[11]=destroy(h);
 Message stale={0};stale.window=h;stale.id=0x100;stale.wp=13;out[12]=!!process(h,&stale);
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
