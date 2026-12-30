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
#define OWNER L"C:\\Users\\Owner"
#define APP OWNER L"\\AppData"
#define OTHER L"C:\\Users\\QASecond"
static int denied(void){U n=GetLastError();return n==2||n==3||n==5;}
void entry(void){
 H k32=LoadLibraryA("KERNEL32.dll");
 Mk mk=(Mk)GetProcAddress(k32,"CreateDirectoryW");
 Unary rm=(Unary)GetProcAddress(k32,"RemoveDirectoryW");
 Unary attr=(Unary)GetProcAddress(k32,"GetFileAttributesW");
 Unary del=(Unary)GetProcAddress(k32,"DeleteFileW");
 Temp temp=(Temp)GetProcAddress(k32,"GetTempPathW");
 if(!mk||!rm||!attr||!del||!temp)ExitProcess(81);
 InitCommonControls();
 U len=temp(128,local);
 if(len!=28)ExitProcess(82);
 const W *paths[]={L"C:\\Users",OWNER,APP,local,L"c:\\uSeRS",L"C:\\USERS\\owner",L"c:\\Users\\OWNER\\appdata"};
 for(U i=0;i<7;i++){
  SetLastError(0);
  if(mk(paths[i],0)||GetLastError()!=183)ExitProcess(90+i);
  if(attr(paths[i])!=16)ExitProcess(100+i);
  if(i!=3&&(rm(paths[i])||!denied()))ExitProcess(110+i);
 }
 if(attr(OTHER)!=0xffffffff||!denied())ExitProcess(121);
 H fd=CreateFileW(OTHER L"\\other.bin",0x80000000u,1,0,3,128,0);
 if(fd!=(H)-1||!denied())ExitProcess(122);
 fd=CreateFileW(APP L"\\secret.bin",0x80000000u,1,0,3,128,0);
 if(fd!=(H)-1||!denied())ExitProcess(123);
 fd=CreateFileW(APP L"\\sandbox.bin",0x40000000u,1,0,1,128,0);
 if(fd!=(H)-1||!denied())ExitProcess(124);
 for(U j=0;j<8;j++)local[len+j]='A'+seed[j]%26;
 if(!mk(local,0))ExitProcess(125);
 const W suffix[]=L"\\proof.bin"; for(U j=0;j<sizeof(suffix)/2;j++)local[len+8+j]=suffix[j];
 fd=CreateFileW(local,0x40000000u,1,0,1,128,0);
 U n=0;
 if(fd==(H)-1||!WriteFile(fd,seed,128,&n,0)||n!=128||!CloseHandle(fd))ExitProcess(126);
 fd=CreateFileW(local,0x80000000u,1,0,3,128,0);
 B actual[128];
 if(fd==(H)-1||!ReadFile(fd,actual,128,&n,0)||n!=128||!CloseHandle(fd))ExitProcess(127);
 for(U j=0;j<128;j++)if(actual[j]!=seed[j])ExitProcess(130);
 U sig=0;for(U j=0;j<128;j++)sig=(sig*131+actual[j])&0xffffff;
 Sleep(2400);
 if(!del(local))ExitProcess(131);
 local[len+8]=0;if(!rm(local))ExitProcess(132);
 ExitProcess(0x38000000|sig);
}
