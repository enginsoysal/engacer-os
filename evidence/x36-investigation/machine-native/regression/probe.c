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


typedef U (__stdcall *Value)(void);
typedef U (__stdcall *InfoEx)(U*);
typedef U (__stdcall *Thread)(void*);
typedef H (__stdcall *Start)(H,H,Thread,void*,U,U*);
typedef U (__stdcall *Wait)(H,U);
typedef U (__stdcall *Status)(H,U*);
static U out[408];static U *volatile anchor=out;static B seed[128];
static Value version,tid;
static InfoEx va,vw;
static U __stdcall collect(void *mem){
 U *a=mem;
 H p;
#ifdef _WIN64
 __asm__ volatile ("movq %%gs:0x60,%0":"=r"(p));
 volatile U *v=(volatile U*)(p+0x118);
#else
 __asm__ volatile ("movl %%fs:0x30,%0":"=r"(p));
 volatile U *v=(volatile U*)(p+0xa4);
#endif
 a[0]=(U)p;a[1]=(U)(((unsigned long long)p)>>32);a[2]=tid();
 if(p){a[3]=v[0];a[4]=v[1];a[5]=v[2]&0xffffu;a[6]=v[3];}
 a[7]=version();
 a[8]=276;a[9]=a[10]=0x12345678;
 a[77]=vw(a+8);
 return a[7]^*(U*)seed;
}
static void check(U *a,InfoEx fn,U n){
 for(U i=0;i<76;i++)a[i]=0x50746a99;
 a[1]=n;a[73]=fn(a+1);
 if(!a[73])a[74]=GetLastError();
}
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);

 H k32=LoadLibraryA("KERNEL32.dll");


 version=(Value)GetProcAddress(k32,"GetVersion");tid=(Value)GetProcAddress(k32,"GetCurrentThreadId");
 va=(InfoEx)GetProcAddress(k32,"GetVersionExA");vw=(InfoEx)GetProcAddress(k32,"GetVersionExW");
 Start start=(Start)GetProcAddress(k32,"CreateThread");
 Wait wait=(Wait)GetProcAddress(k32,"WaitForSingleObject");
 Status status=(Status)GetProcAddress(k32,"GetExitCodeThread");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(k32,"GetSystemCpuSetInformation")==0;out[4]=GetLastError();
 if(!va||!vw||!version||!start||!wait||!status||!tid)goto report;
 InitCommonControls();
 collect(out+12);
 H h=start(0,0,collect,out+92,0,out+5);
 out[6]=!!h;if(!h){out[7]=GetLastError();goto report;}
 out[7]=wait(h,30000);out[8]=status(h,out+9);out[10]=CloseHandle(h);
 check(out+172,va,148);check(out+248,vw,284);check(out+324,va,156);
 U malformed[2]={275,0x5522};out[400]=vw(malformed);out[401]=GetLastError();out[402]=malformed[0];out[403]=malformed[1];
 out[404]=va(0);out[405]=GetLastError();
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
