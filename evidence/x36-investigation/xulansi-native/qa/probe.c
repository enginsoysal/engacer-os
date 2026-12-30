#include "prefix.h"
API H CreateMutexA(void*,U,const char*);
API H CreateMutexW(void*,U,const W*);
API U ReleaseMutex(H);
API H OpenEventA(U,U,const char*);
API H CreateEventW(void*,U,U,const W*);
API U SetEvent(H);
API U ResetEvent(H);
API U WaitForSingleObject(H,U);
API H OpenFileMappingA(U,U,const char*);
API H CreateFileMappingW(H,void*,U,U,U,const W*);
API B* MapViewOfFile(H,U,U,U,H);
API U UnmapViewOfFile(B*);
API H CreateNamedPipeW(const W*,U,U,U,U,U,U,void*);
API U WaitNamedPipeA(const char*,U);
API U WaitNamedPipeW(const W*,U);
API U GetComputerNameExA(U,B*,U*);
API U GetComputerNameExW(U,W*,U*);
API U GetComputerNameW(W*,U*);
API U QueryFullProcessImageNameA(H,U,B*,U*);
API U QueryFullProcessImageNameW(H,U,W*,U*);
static const B seed[128]={
#include "seed.h"
};
static U out[512],n;
static B names[512];
static W wide[512];
static void add(U u){out[n++]=u;}
static void valid(U u){add(!!u);add(u?0:GetLastError());}
static void same(U x,U y){
 U equal=(x==y&&x<511&&names[x]==0&&wide[x]==0);
 if(equal)for(U i=0;i<x;i++)if(wide[i]!=names[i])equal=0;
 add(equal);
}
#define PIPEA "\\\\.\\pipe\\WinTest36"
#define PIPEW L"\\\\.\\pipe\\WinTest36"
void entry(void){
 InitCommonControls();
 H a=CreateMutexA(0,1,"Qs36"),b=CreateMutexW(0,0,L"Qs36");add(!!a&&!!b);add(GetLastError());
 add(ReleaseMutex(b));add(WaitForSingleObject(b,15));add(ReleaseMutex(a));add(CloseHandle(a));add(CloseHandle(b));
 valid(!!OpenEventA(0x100000,0,"Event36"));a=CreateEventW(0,1,0,L"Event36");b=OpenEventA(0x100002,0,"Event36");
 add(!!a&&!!b);add(WaitForSingleObject(b,0));add(SetEvent(a));add(WaitForSingleObject(b,0));add(ResetEvent(b));add(WaitForSingleObject(a,0));add(CloseHandle(a));add(CloseHandle(b));
 valid(!!OpenFileMappingA(4,0,"Map36"));a=CreateFileMappingW(~(H)0,0,4,0,4096,L"Map36");b=OpenFileMappingA(2,0,"Map36");
 add(!!a&&!!b);volatile B*x=MapViewOfFile(a,2,0,0,4096),*y=MapViewOfFile(b,2,0,0,4096);
 add(!!x&&!!y);
 if(x&&y){
    B*result=(B*)(out+128);
    for(U i=0;i<64;i++){x[i]=seed[i];result[i]=y[i];y[100+i]=seed[i+64];result[64+i]=x[100+i];}
 }
 add(UnmapViewOfFile((B*)x));add(UnmapViewOfFile((B*)y));add(CloseHandle(a));add(CloseHandle(b));
 valid(WaitNamedPipeA(PIPEA,40));a=CreateNamedPipeW(PIPEW,3,0,1,512,512,0,0);add(a!=~(H)0);
 valid(WaitNamedPipeA(PIPEA,50));valid(WaitNamedPipeW(PIPEW,50));
 b=CreateFileW(PIPEW,0xc0000000,0,0,3,0,0);add(b!=~(H)0);
 U got=0,written=0;
 if(b!=~(H)0&&WriteFile(b,seed,19,&written,0)&&written==19)valid(ReadFile(a,out+160,19,&got,0));else valid(0);
 add(got);valid(WaitNamedPipeA(PIPEA,20));add(CloseHandle(b));add(CloseHandle(a));valid(WaitNamedPipeA(PIPEA,20));
 U i=512,j=512;valid(GetComputerNameExA(0,names,&i));valid(GetComputerNameExW(0,wide,&j));same(i,j);
 for(U k=0;k<16;k++)((B*)(out+168))[k]=names[k];
 j=512;valid(GetComputerNameW(wide,&j));same(i,j);add(i);
 i=1;j=1;names[0]=77;wide[0]=88;valid(GetComputerNameExA(0,names,&i));valid(GetComputerNameW(wide,&j));add(i);add(j);add(names[0]);add(wide[0]);
 valid(GetComputerNameExA(99,names,&i));
 i=512;j=512;
 valid(QueryFullProcessImageNameA(~(H)0,0,names,&i));valid(QueryFullProcessImageNameW(~(H)0,0,wide,&j));same(i,j);
 for(U k=0;k<=i&&k<512;k++)((B*)(out+192))[k]=names[k];
 j=i;names[0]=131;valid(QueryFullProcessImageNameA(~(H)0,0,names,&j));add(names[0]);add(i==j);
 j=511;valid(QueryFullProcessImageNameA(0,0,names,&j));valid(QueryFullProcessImageNameA(~(H)0,2,names,&j));
 out[127]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);}

