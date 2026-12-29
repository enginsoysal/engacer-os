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

typedef H (__stdcall *Loader)(H,H);
typedef H (__stdcall *Cursor)(H);
static U out[64];static U *volatile anchor=out;static B seed[128];
static U good[]={8,32};static Class wc;
static W title[]=L"Cursor 000";
static U ids[]={32512,32513,32642,32643,32644,32645};
static H objects[7];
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

 Loader load=(Loader)GetProcAddress(user,"LoadCursorW");
 Cursor set=(Cursor)GetProcAddress(user,"SetCursor");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(user,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!init;out[6]=!!info;out[7]=!!create;out[8]=!!destroy;out[9]=!!send;
 out[10]=!!load;out[11]=!!set;
 for(U i=5;i<=11;i++)if(!out[i])goto report;
 InitCommonControls();out[12]=init(good);out[13]=info(0,PROGRESS,&wc);
 U k=fresh*8;for(U i=0;i<3;i++)title[7+i]='0'+seed[k+i]%10;
 H h=create(0,PROGRESS,title,0x10000000,166,114,414,256,0,0,0,0);
 out[14]=!!h;if(!h)goto report;
 out[15]=send(h,0x402,72,0)==0;out[16]=send(h,0x408,0,0)==72;
#if defined(_WIN64)
 out[17]=update(h);
#endif
 for(U i=0;i<6;i++){
   H obj=objects[i]=load(0,ids[i]);
   out[18+i]=obj!=0;out[24+i]=load(0,ids[i])==obj;
   for(U j=0;j<i;j++)if(objects[j]==obj)out[30]++;
 }
 SetLastError(0);out[31]=!!load(0,0x7654);out[32]=GetLastError();
 SetLastError(0);out[33]=!!load(user,32512);out[34]=GetLastError();
 H prev=objects[0];
 for(U step=0;step<8;step++){
   U idx=(step==7?0:step);
   if(step>=2&&step<=5)idx=2+((step-2+seed[k+4])%4);
   out[35+step]=set(objects[idx])==prev;
   prev=objects[idx];
   if(step==1){SetLastError(0);out[43]=!!set(0x75689);out[44]=GetLastError();}
   Sleep(4200);
 }
 out[45]=destroy(h);
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
