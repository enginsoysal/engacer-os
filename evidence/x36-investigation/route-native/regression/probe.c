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

API U GetTickCount(void);
API U GetCurrentThreadId(void);
typedef struct {H window;U id;H wp,lp;U time;int x,y;} Message;
_Static_assert(sizeof(Message)==(sizeof(H)==4?28:48),"message");
typedef H (__stdcall *Dispatch)(const Message*);
typedef int (__stdcall *Get)(Message*,H,U,U);
typedef U (__stdcall *Peek)(Message*,H,U,U,U);
typedef W (__stdcall *Register)(Class*);
typedef U (__stdcall *Remove)(const W*,H);
typedef H (__stdcall *Set)(H,H,U,H);
typedef U (__stdcall *Kill)(H,H);
typedef U (__stdcall *Exit)(U,U);
static U out[144];static U *volatile anchor=out;static B seed[128];
static U good[]={8,32};static Class wc,query;
static W title[]=L"Timer 000";
static volatile U calls,messages,faults,thread,stamp;
static volatile H target,key;
static Send def;
__declspec(dllexport) __attribute__((noinline)) H __stdcall on_message(H h,U msg,H w,H l){
 if(msg==129)return 1;
 if(msg==1)return 0;
 if(msg==0x113){
   if(h!=target||w!=key||l||GetCurrentThreadId()!=thread)faults++;
   messages++;
   return (H)(seed[39]+1);
 }
 return def(h,msg,w,l);
}
__declspec(dllexport) __attribute__((noinline)) void __stdcall on_timer(H h,U msg,H w,U t){
 if(h!=target||msg!=0x113||w!=key||t!=stamp||GetCurrentThreadId()!=thread)faults++;
 calls++;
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

 Register reg=(Register)GetProcAddress(user,"RegisterClassW");
 Remove remove=(Remove)GetProcAddress(user,"UnregisterClassW");
 Window destroy=(Window)GetProcAddress(user,"DestroyWindow");
 Set set=(Set)GetProcAddress(user,"SetTimer");
 Kill kill=(Kill)GetProcAddress(user,"KillTimer");
 Peek peek=(Peek)GetProcAddress(user,"PeekMessageW");
 Get get=(Get)GetProcAddress(user,"GetMessageW");
 Dispatch dispatch=(Dispatch)GetProcAddress(user,"DispatchMessageW");
 Exit leave=(Exit)GetProcAddress(user,"ExitWindowsEx");
 def=(Send)GetProcAddress(user,"DefWindowProcW");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(user,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!init;out[6]=!!info;out[7]=!!create;out[8]=!!destroy;out[9]=!!reg;out[10]=!!remove;
 out[11]=!!set;out[12]=!!kill;out[13]=!!get;out[14]=!!peek;out[15]=!!dispatch;out[16]=!!leave;out[17]=!!def;
 for(U i=5;i<=17;i++)if(!out[i])goto report;
 InitCommonControls();out[18]=init(good);
 U k=fresh*12;for(U i=0;i<3;i++)title[6+i]='0'+seed[k+i]%10;
 wc.name=title;wc.style=3;wc.proc=(H)on_message;
 W atom=reg(&wc);out[19]=atom!=0;if(!atom)goto report;
 out[20]=info(0,title,&query);out[21]=query.proc==(H)on_message;
 H a=create(0,title,L"Clock events",0x10cf0000,142,107,412,286,0,0,0,0);
 out[22]=!!a;if(!a)goto report;
 thread=GetCurrentThreadId();out[23]=!!thread;
 static const U flags[]={0,1,2,0x80000000u};
 for(U i=0;i<4;i++){SetLastError(0);out[24+2*i]=leave(flags[i],0);out[25+2*i]=GetLastError();}
 Message m;
 H ident=(H)0x0348d261a2144000ULL|seed[k+4];
 U ms=100+(seed[k+6]%8)*10;
 out[32]=set(a,ident,ms,0)==ident;out[33]=kill(a,ident);Sleep(ms+50);
 out[34]=peek(&m,a,0x113,0x113,1);
 for(U step=0;step<3;step++){
   U *r=out+36+step*30;
   target=step==2?0:a;
   H wanted=step==2?0:ident;
   H filter=step==2?(H)-1:a;
   U period=80+(seed[k+step+7]%11)*10;
   H procedure=step?(H)on_timer:0;
   U start=GetTickCount();
   key=set(target,wanted,period,procedure);
   r[0]=wanted?key==wanted:key!=0;if(!key)goto report;
   r[1]=period;
   for(U repeat=0;repeat<2;repeat++){
     U *t=r+2+repeat*12;
     t[0]=(U)get(&m,filter,0x113,0x113);
     U end=GetTickCount();t[1]=end-start;t[2]=m.time-start;start=m.time;
     t[3]=m.id;t[4]=m.window==target;t[5]=m.wp==key;t[6]=m.lp==procedure;
     t[7]=calls;t[8]=messages;stamp=m.time;t[9]=(U)dispatch(&m);
     t[10]=calls;t[11]=messages;
   }
   r[26]=kill(target,key);r[27]=kill(target,key);Sleep(period+50);
   r[28]=peek(&m,filter,0x113,0x113,1);r[29]=faults;
 }
 out[126]=destroy(a);
 SetLastError(0);out[127]=!!set(a,ident,ms,0);out[128]=GetLastError();
 SetLastError(0);out[129]=kill(a,ident);out[130]=GetLastError();
 out[131]=remove(title,0);
report:

 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
