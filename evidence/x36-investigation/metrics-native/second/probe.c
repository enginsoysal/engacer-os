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

typedef H (__stdcall *Acquire)(H);
typedef U (__stdcall *Release)(H,H);
typedef int (__stdcall *Metric)(int);
typedef U (__stdcall *Spi)(U,U,void*,U);
typedef int (__stdcall *Caps)(H,int);
static U out[96];static U *volatile anchor=out;static B seed[128];
static U good[]={8,32};static Class wc;
static int indexes[]={0,1,78,79,76,77,80,81},capsidx[]={8,10,12,14,88,90};
static void reset(U offset){for(U i=0;i<6;i++)out[offset+i]=0xcee40a00+i;}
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

 H gdi=LoadLibraryA("GDI32.dll");
 Window destroy=(Window)GetProcAddress(user,"DestroyWindow");
 Acquire acquire=(Acquire)GetProcAddress(user,"GetDC");
 Release release=(Release)GetProcAddress(user,"ReleaseDC");
 Metric metric=(Metric)GetProcAddress(user,"GetSystemMetrics");
 Spi spi=(Spi)GetProcAddress(user,"SystemParametersInfoW");
 Caps caps=(Caps)GetProcAddress(gdi,"GetDeviceCaps");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(user,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!init;out[6]=!!info;out[7]=!!create;out[8]=!!destroy;out[9]=!!acquire;
 out[10]=!!release;out[11]=!!metric;out[12]=!!spi;out[13]=!!caps;
 for(U i=5;i<=13;i++)if(!out[i])goto report;
 InitCommonControls();out[14]=init(good);out[15]=info(0,PROGRESS,&wc);
 H h=create(0,PROGRESS,L"Display",0x10000000,151,108,398,248,0,0,0,0);
 out[16]=!!h;if(!h)goto report;
 H dc=acquire(h);out[17]=!!dc;
 for(U i=0;i<8;i++)out[18+i]=(U)metric(indexes[i]);
 for(U i=0;i<6;i++)out[26+i]=(U)caps(dc,capsidx[i]);
 reset(32);out[38]=spi(48,0,out+33,0);
 U bad=0x5a00+seed[fresh];out[39]=bad;
 SetLastError(0);out[40]=(U)metric(bad);out[41]=GetLastError();
 SetLastError(0);out[42]=(U)caps(dc,bad);out[43]=GetLastError();
 reset(44);SetLastError(0);out[50]=spi(bad,0,out+45,0);out[51]=GetLastError();
 reset(52);SetLastError(0);out[58]=spi(48,0,out+53,1);out[59]=GetLastError();
 SetLastError(0);out[60]=spi(48,0,0,0);out[61]=GetLastError();
 Sleep(4200);
 out[62]=release(h,dc);
 SetLastError(0);out[63]=(U)caps(dc,8);out[64]=GetLastError();
 out[65]=destroy(h);
 SetLastError(0);out[66]=(U)caps(dc,10);out[67]=GetLastError();
 out[68]=(U)metric(1);out[69]=spi(48,0,out+70,0);
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
