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
static U out[64];static U *volatile anchor=out;static B seed[128];
static Load load;static Get get;static Free release;
static void check(U i,const W *name,H file,U flags){
 SetLastError(0);out[i]=!!load(name,file,flags);out[i+1]=GetLastError();
}
static void attempt(U base,const W *name,U flags,U offset){
 U *r=out+base;
 SetLastError(0);H x=load(name,0,flags);
 r[0]=!!x;r[1]=x?0:GetLastError();if(!x)return;
 r[2]=get(L"tree.dll")==x;H y=get(L"leaf.dll");r[3]=y!=0&&y!=x;
 Calc f=(Calc)GetProcAddress(x,"Tree");Calc g=(Calc)GetProcAddress(y,"Leaf");
 r[4]=!!f;r[5]=!!g;
 U *v=(U*)(seed+offset);
 for(U j=0;j<4;j++){if(f)r[6+j]=f(v[j*2],v[j*2+1]);if(g)r[10+j]=g(v[j*2],v[j*2+1]);}
 r[14]=release(x);r[15]=!get(L"tree.dll");r[16]=!get(L"leaf.dll");
}
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);

 H k32=LoadLibraryA("KERNEL32.dll");
 load=(Load)GetProcAddress(k32,"LoadLibraryExW");get=(Get)GetProcAddress(k32,"GetModuleHandleW");
 release=(Free)GetProcAddress(k32,"FreeLibrary");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(k32,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!load;out[6]=!!get;out[7]=!!release;
 if(!load||!get||!release)goto report;
 InitCommonControls();
 out[8]=!get(L"tree.dll");out[9]=!get(L"leaf.dll");
 check(10,L"tree.dll",0,0x800);
 check(12,L"missingQA",0,0);
 check(14,L"tree.dll",0,0x100);
 check(16,L"tree.dll",1,0);
 check(18,L"tree.dll",0,2);
 check(54,L"nosym.dll",0,0x200);
 check(56,L"nodep.dll",0,0x200);
 out[58]=!get(L"nosym.dll");out[59]=!get(L"nodep.dll");
 attempt(20,L"tree",0x200,fresh*64);
 attempt(37,L"tree.dll",0,32+fresh*64);
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
