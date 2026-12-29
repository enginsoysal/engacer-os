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

typedef U (__stdcall *Position)(H,H,int,int,int,int,U);
typedef U (__stdcall *Show)(H,int);
typedef U (__stdcall *Rect)(H,U*);
static U out[128];static U *volatile anchor=out;static B seed[128];
static U good[]={8,32};static Class wc;
static W title[]=L"Window 000";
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

 Position pos=(Position)GetProcAddress(user,"SetWindowPos");
 Show show=(Show)GetProcAddress(user,"ShowWindow");
 Rect outer=(Rect)GetProcAddress(user,"GetWindowRect");
 Rect client=(Rect)GetProcAddress(user,"GetClientRect");
 Window visible=(Window)GetProcAddress(user,"IsWindowVisible");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(user,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!init;out[6]=!!info;out[7]=!!create;out[8]=!!destroy;out[9]=!!send;
 out[10]=!!pos;out[11]=!!show;out[12]=!!outer;out[13]=!!client;out[14]=!!visible;
 for(U i=5;i<=14;i++)if(!out[i])goto report;
 InitCommonControls();out[15]=init(good);out[16]=info(0,PROGRESS,&wc);
 U k=fresh*12;for(U i=0;i<3;i++)title[7+i]='0'+seed[k+i]%10;
 H h=create(0,PROGRESS,title,0x10000000,142,107,412,254,0,0,0,0);
 out[17]=!!h;if(!h)goto report;
 U percent=47+seed[k+3]%28;out[18]=send(h,0x402,percent,0)==0;out[19]=send(h,0x408,0,0)==percent;
 for(U step=0;step<7;step++){
   U *r=out+20+step*13;
   if(step==1)r[0]=pos(h,0,300+seed[k+4]%31,163+seed[k+5]%25,480+seed[k+6]%35,305+seed[k+7]%27,0x14);
   if(step==2)r[0]=pos(h,0,533+seed[k+8]%35,249+seed[k+9]%45,355,214,0x15);
   if(step==3)r[0]=pos(h,0,62,81,355+seed[k+10]%32,219+seed[k+11]%22,0x16);
   if(step==4){
      SetLastError(0);out[111]=pos(h,0,94,105,-1,208,0x14);out[112]=GetLastError();
      SetLastError(0);out[113]=pos(h,0,94,105,372,16385,0x14);out[114]=GetLastError();
      SetLastError(0);out[115]=pos(h,0,94,105,372,208,0x80000014);out[116]=GetLastError();
      r[0]=pos(h,0,42,61,407,278,0x17);
   }
   if(step==5)r[0]=show(h,0);
   if(step==6)r[0]=show(h,5);
   r[1]=visible(h);r[2]=outer(h,r+3);r[7]=client(h,r+8);r[12]=send(h,0x408,0,0);
#if defined(_WIN64)
   if(!step)out[117]=update(h);
#endif
   if(step!=4)Sleep(4500);
 }
 out[118]=destroy(h);
 SetLastError(0);out[119]=pos(h,0,100,100,380,265,0x14);out[120]=GetLastError();
 SetLastError(0);out[121]=show(h,5);out[122]=GetLastError();
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
