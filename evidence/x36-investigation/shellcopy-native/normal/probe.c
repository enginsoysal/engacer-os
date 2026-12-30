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

typedef U (__stdcall *Temp)(U,W*);
typedef U (__stdcall *Mk)(const W*,void*);
typedef U (__stdcall *Unary)(const W*);

static W local[128];
static const B seed[128]={
#include "seed.h"
};

typedef U (__stdcall *Move)(const W*,const W*);
typedef U (__stdcall *Flags)(const W*,const W*,U);
#define PR L"C:\\Users\\Owner\\Documents"
#define DIR PR L"\\QATransfer"
#define DEST DIR L"\\"
#define TMP L"C:\\Users\\Owner\\AppData\\Temp\\"
static U out[128];
static B data[8307],readback[8307];
static U write(const W *path,const void *p,U bytes){
 H f=CreateFileW(path,0x40000000,1,0,1,128,0);if(f==(H)-1)return GetLastError();
 U n=0;if(!WriteFile(f,p,bytes,&n,0)||n!=bytes)return GetLastError()+10000;
 if(!CloseHandle(f))return GetLastError()+20000;return 0;
}
static U read(const W *path,const void *p,U bytes){
 H f=CreateFileW(path,0x80000000,1,0,3,128,0);if(f==(H)-1)return GetLastError();
 U n=0;if(!ReadFile(f,readback,sizeof readback,&n,0))return GetLastError()+10000;
 if(!CloseHandle(f))return GetLastError()+20000;
 if(n!=bytes)return 30000+n;
 for(U i=0;i<bytes;i++)if(readback[i]!=((const B*)p)[i])return 40000+i;
 return 0;
}
#define CHECK(i,call) do{SetLastError(0);out[i]=!!(call);out[(i)+1]=out[i]?0:GetLastError();}while(0)

#if __SIZEOF_POINTER__==4
#pragma pack(push,1)
#endif
typedef struct {H window;U op;const W*from;const W*to;W flags;U aborted;H mapping,title;} Operation;
#if __SIZEOF_POINTER__==4
#pragma pack(pop)
#endif
_Static_assert(sizeof(Operation)==(sizeof(H)==4?30:56),"SDK width");
_Static_assert(__builtin_offsetof(Operation,aborted)==(sizeof(H)==4?18:36),"SDK offset");
typedef U (__stdcall *Shell)(Operation*);
typedef U (__stdcall *Attr)(const W*,U);
static Shell shell;
static void test(U i,const W*from,const W*to,U flags){
 Operation op;
 op.window=0;op.op=2;op.from=from;op.to=to;op.flags=flags;op.aborted=0x5a5a;op.mapping=0;op.title=0;
 out[i]=shell(&op);out[i+1]=op.aborted;
 if(op.window||op.op!=2||op.from!=from||op.to!=to||op.flags!=flags||op.mapping||op.title)out[90]++;
}
#define F(n) TMP L"transfer" n L".bin\0"
#define D DIR L"\0"
void entry(void){
 H k32=LoadLibraryA("KERNEL32.dll");
 Mk mk=(Mk)GetProcAddress(k32,"CreateDirectoryW");
 Flags cp=(Flags)GetProcAddress(k32,"CopyFileW");
 Attr attr=(Attr)GetProcAddress(k32,"SetFileAttributesW");
 Temp temp=(Temp)GetProcAddress(k32,"GetTempPathW");
 H module=LoadLibraryA("SHELL32.dll");
 shell=(Shell)GetProcAddress(module,"SHFileOperationW");
 if(!mk||!attr||!shell||!cp||!temp)ExitProcess(81);
 InitCommonControls();
 out[0]=temp(128,local);
 if(out[0]!=28)ExitProcess(82);
 for(U j=0;j<=28;j++)if(local[j]!=TMP[j])ExitProcess(83);
 out[1]=GetCurrentProcessId();
 for(U i=0;i<8307;i++)data[i]=seed[i%128]^(i>>6);
 CHECK(2,mk(PR,0));CHECK(4,mk(DIR,0));CHECK(6,mk(DIR,0));
 out[8]=write(DEST L"transferB.bin",seed,128);
 out[9]=write(F(L"A"),data,8307);
 out[10]=write(F(L"B"),data+3,7901);
 out[11]=write(F(L"C"),data+17,6901);
 out[12]=write(F(L"D"),data+19,5300);
 out[13]=write(DEST L"transferD.bin",seed,128);
 CHECK(14,attr(DEST L"transferD.bin",1));
 Sleep(1300);
 test(16,F(L"A"),D,0x614);
 test(18,F(L"B"),DEST L"\0",0x614);
 test(20,F(L"C") F(L"A"),D,0x614);
 test(22,F(L"C"),D TMP L"\0",0x614);
 test(24,TMP L"transfer*.bin\0",D,0x614);
 test(26,F(L"C"),DIR L"\\*\0",0x614);
 test(28,F(L"A"),TMP L"\0",0x614);
 test(30,F(L"D"),D,0x614);
 test(32,F(L"C"),D,0x654);
 test(34,F(L"Missing"),D,0x614);
 test(36,F(L"C"),DIR L"\\Absent\0",0x614);
 test(38,0,D,0x614);
 test(40,F(L"C"),0,0x614);
 test(42,F(L"C") L"Q",D,0x614);
 test(44,F(L"C"),D L"Q",0x614);
 test(46,L"transferC.bin\0",D,0x614);
 CHECK(48,cp(F(L"C"),DEST L"ordinary.bin",1));
 CHECK(50,cp(F(L"B"),DEST L"ordinary.bin",1));
 CHECK(52,cp(F(L"C"),DEST L"transferD.bin",0));
 out[54]=read(DEST L"transferA.bin",data,8307);
 out[55]=read(DEST L"transferB.bin",data+3,7901);
 out[56]=read(DEST L"transferC.bin",data+17,6901);
 out[57]=read(DEST L"transferD.bin",seed,128);
 out[58]=read(DEST L"ordinary.bin",data+17,6901);
 out[59]=read(F(L"A"),data,8307);
 out[60]=read(F(L"B"),data+3,7901);
 out[61]=read(F(L"C"),data+17,6901);
 out[62]=read(F(L"D"),data+19,5300);
 if(write(TMP L"proof.bin",out,sizeof out))ExitProcess(109);
 U sig=0;for(U j=0;j<128;j++)sig=(sig*131+out[j])&0xffffff;
 Sleep(3300);
 ExitProcess(0x38000000|sig);
}
