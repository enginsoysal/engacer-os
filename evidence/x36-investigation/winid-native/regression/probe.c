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

typedef H (__stdcall *Load)(const W*,H,U);
typedef H (__stdcall *Get)(const W*);
typedef U (__stdcall *Free)(H);
typedef U (__cdecl *Calc)(U,U);

typedef int (__stdcall *LoadStr)(H,U,W*,int);
static U out[344];static U *volatile anchor=out;static B seed[128];
static LoadStr rd;static H loaded;
static void check(U j,H mod,U id,int cap){
 U *a=out+16+j*20;
 W b[32];for(U i=0;i<32;i++)b[i]=0x6acd;
 SetLastError(0);a[0]=rd(mod,id,b+1,cap);a[1]=GetLastError();
 for(U i=0;i<16;i++)a[2+i]=b[2*i]|((U)b[2*i+1]<<16);
}
static void direct(U j,H mod,U id){
 U *a=out+16+j*20;
 struct {H lo;const W *p;H hi;} v={0x13572468,0,0x76543210};
 SetLastError(0);a[0]=rd(mod,id,(W*)&v.p,0);a[1]=GetLastError();
 a[2]=v.lo==0x13572468;a[3]=v.hi==0x76543210;
 H p=(H)v.p;
 a[4]=p>=mod && p-mod<0x10000;
 if(a[4]&&a[0]<=15)for(U i=0;i<a[0];i++)a[5+i]=v.p[i];
}
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);

 H k32=LoadLibraryA("KERNEL32.dll");

 H ui=LoadLibraryA("USER32.dll");
 rd=(LoadStr)GetProcAddress(ui,"LoadStringW");
 Load load=(Load)GetProcAddress(k32,"LoadLibraryExW");Get get=(Get)GetProcAddress(k32,"GetModuleHandleW");
 Free release=(Free)GetProcAddress(k32,"FreeLibrary");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=!!rd;out[4]=!!load;out[5]=!!get;out[6]=!!release;
 if(!rd||!load||!get||!release)goto report;
 InitCommonControls();
 H self=get(0);out[7]=!!self;
 loaded=load(L"leaf.dll",0,0x200);out[8]=!!loaded;out[9]=loaded!=self;
 if(!loaded||!self)goto report;
 Calc fn=(Calc)GetProcAddress(loaded,"Leaf");out[10]=!!fn;if(fn)out[11]=fn(seed[fresh],seed[9+fresh]);
 check(0,self,15,28);check(1,loaded,15,28);check(2,self,16,28);check(3,loaded,16,28);
 direct(4,self,15);direct(5,loaded,16);
 check(6,loaded,15,5);check(7,self,16,1);
 check(8,self,88,21);check(9,loaded,88,21);check(10,self,17,21);
 check(11,loaded,15,-1);
 out[12]=release(loaded);out[13]=!get(L"leaf.dll");
 check(12,loaded,15,25);check(13,self,16,25);
 SetLastError(0);out[14]=rd(self,15,0,0);out[15]=GetLastError();
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
