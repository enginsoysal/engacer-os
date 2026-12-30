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
void entry(void){
 H k32=LoadLibraryA("KERNEL32.dll");
 Mk mk=(Mk)GetProcAddress(k32,"CreateDirectoryW");
 Move mv=(Move)GetProcAddress(k32,"MoveFileW");
 Flags ex=(Flags)GetProcAddress(k32,"MoveFileExW");
 Flags cp=(Flags)GetProcAddress(k32,"CopyFileW");
 Temp temp=(Temp)GetProcAddress(k32,"GetTempPathW");
 if(!mk||!mv||!ex||!cp||!temp)ExitProcess(81);
 InitCommonControls();
 out[0]=temp(128,local);
 if(out[0]!=28)ExitProcess(82);
 for(U j=0;j<=28;j++)if(local[j]!=TMP[j])ExitProcess(83);
 out[1]=GetCurrentProcessId();
 for(U i=0;i<8307;i++)data[i]=seed[i%128]^(i>>6);
 CHECK(2,mk(PR,0));CHECK(4,mk(DIR,0));CHECK(6,mk(DIR,0));
 out[8]=write(DEST L"direct.bin",seed,128);
 out[9]=write(TMP L"transferA.bin",data,8307);
 out[10]=write(TMP L"transferB.bin",data+3,7901);
 out[11]=write(TMP L"transferC.bin",data+17,6901);
 out[12]=write(TMP L"transferD.bin",data+19,5300);
 out[13]=write(TMP L"transferE.bin",data+29,7240);
 out[14]=write(DEST L"replace.bin",seed,128);
 out[15]=write(TMP L"transferF.bin",data+31,5984);
 Sleep(900);
 CHECK(16,mv(TMP L"transferA.bin",DEST L"a.bin"));
 CHECK(18,ex(TMP L"transferB.bin",DEST L"b.bin",0));
 CHECK(20,cp(TMP L"transferC.bin",DEST L"c.bin",1));
 CHECK(22,ex(TMP L"transferD.bin",DEST L"replace.bin",1));
 CHECK(24,ex(TMP L"transferE.bin",DEST L"e.bin",3));
 CHECK(26,cp(TMP L"transferC.bin",DEST L"direct.bin",1));
 CHECK(28,mv(TMP L"transferC.bin",DEST L"direct.bin"));
 CHECK(30,mv(TMP L"absent.bin",DEST L"absent.bin"));
 out[32]=read(DEST L"direct.bin",seed,128);
 out[33]=read(DEST L"a.bin",data,8307);
 out[34]=read(DEST L"b.bin",data+3,7901);
 out[35]=read(DEST L"c.bin",data+17,6901);
 out[36]=read(DEST L"replace.bin",data+19,5300);
 out[37]=read(DEST L"e.bin",data+29,7240);
 out[38]=read(TMP L"transferC.bin",data+17,6901);
 out[39]=read(TMP L"transferA.bin",data,8307);
 out[40]=read(TMP L"transferB.bin",data+3,7901);
 out[41]=read(TMP L"transferD.bin",data+19,5300);
 out[42]=read(TMP L"transferE.bin",data+29,7240);
 CHECK(44,ex(TMP L"transferF.bin",DEST L"direct.bin",2));
 CHECK(46,ex(TMP L"transferF.bin",DEST L"delayed.bin",4));
 CHECK(48,ex(TMP L"transferF.bin",DEST L"f.bin",2));
 out[50]=read(DEST L"f.bin",data+31,5984);
 out[51]=read(TMP L"transferF.bin",data+31,5984);
 out[52]=read(DEST L"direct.bin",seed,128);
 if(write(TMP L"proof.bin",out,sizeof out))ExitProcess(109);
 U sig=0;for(U j=0;j<128;j++)sig=(sig*131+out[j])&0xffffff;
 Sleep(3300);
 ExitProcess(0x38000000|sig);
}
