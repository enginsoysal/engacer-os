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


typedef H (__stdcall *Popup)(H);
static U out[64];static U *volatile anchor=out;static B seed[128];
static H a[3];static Window set;static Popup get;
static void check(U k,U who){
 U i=20+4*k;
 out[i]=!!set(a[who]);
 for(U j=0;j<90;j++){Sleep(100);if(get(a[0])==a[who])break;}
 out[i+1]=get(a[0])==a[who];
 out[i+2]=get(a[1])==a[1]&&get(a[2])==a[2];
 Sleep(7500);
 out[i+3]=get(a[0])==a[who];
}
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);



 InitCommonControls();
 H user=LoadLibraryA("USER32.dll");
 Create create=(Create)GetProcAddress(user,"CreateWindowExW");
 Window destroy=(Window)GetProcAddress(user,"DestroyWindow");
 Send send=(Send)GetProcAddress(user,"SendMessageW");
 set=(Window)GetProcAddress(user,"SetForegroundWindow");
 get=(Popup)GetProcAddress(user,"GetLastActivePopup");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(user,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 if(!create||!destroy||!send||!set||!get)goto report;
 for(U i=0;i<3;i++){
    a[i]=create(0,PROGRESS,i==0?L"Master":i==1?L"First":L"Second",i?0x90000000:0x10000000,142,107,412,254,i?a[0]:0,0,0,0);
    out[5+i]=!!a[i];if(!a[i])goto report;
    U pos=10+30*i+seed[3*fresh+i]%16;
    send(a[i],0x402,pos,0);
#ifdef _WIN64
    Window update=(Window)GetProcAddress(user,"UpdateWindow");
    if(!update||!update(a[i]))ExitProcess(85);
#endif
    out[8+i]=send(a[i],0x408,0,0);
    if(!i)out[11]=get(a[0])==a[0];
 }
 Sleep(4000);out[12]=a[1]!=a[0]&&a[2]!=a[1]&&a[2]!=a[0];
 check(0,0);check(1,1);check(2,2);check(3,1);check(4,0);check(5,2);
 out[44]=destroy(a[2]);SetLastError(0);out[45]=!!get(a[2]);out[46]=GetLastError();
 out[47]=!!set(a[0]);Sleep(1750);out[48]=get(a[0])==a[0];
 out[49]=destroy(a[1]);out[50]=get(a[0])==a[0];Sleep(5700);out[51]=destroy(a[0]);
 SetLastError(0);out[52]=!!get(a[0]);out[53]=GetLastError();
 SetLastError(0);out[54]=!!get(0);out[55]=GetLastError();
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
