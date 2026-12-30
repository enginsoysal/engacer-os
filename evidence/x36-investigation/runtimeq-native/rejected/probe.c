#include "prefix.h"
API U K32EnumProcessModules(H,H*,U,U*);
API U QueryUnbiasedInterruptTime(H*);
API void QueryUnbiasedInterruptTimePrecise(H*);
API U GetTickCount(void);
API U QueryPerformanceFrequency(H*);
API U QueryPerformanceCounter(H*);
API U FreeLibrary(H);
API H GetModuleHandleA(const char*);
#define SELF ((H)-1)
static H rec[128];
static B seed[128]={
#include "seed.h"
};
static void sample(U o){
 rec[o]=GetTickCount();rec[o+1]=QueryUnbiasedInterruptTime(&rec[o+2]);
 QueryUnbiasedInterruptTimePrecise(&rec[o+3]);rec[o+4]=QueryPerformanceCounter(&rec[o+5]);
}
static void modules(U off,H handle,U bytes,int mode){
 H *p=rec+off;U size=12345678;
 p[3]=p[4]=p[5]=p[6]=0x1234;
 SetLastError(0);
 p[0]=!!K32EnumProcessModules(handle,mode==1?0:p+3,bytes,mode==2?0:&size);
 p[1]=p[0]?0:GetLastError();p[2]=size;
}
typedef U (*tag)(U);
void entry(void){
 InitCommonControls(); rec[0]=GetModuleHandleA(0);rec[1]=GetCurrentProcessId();
 modules(8,SELF,0,1);modules(16,SELF,24,0);
 H d=LoadLibraryA("myqa.dll");rec[2]=d;
 if(d){
   tag f=(tag)GetProcAddress(d,"tag");
   if(f){rec[3]=f(0x6370+seed[7]);rec[4]=f(0x4304+seed[29]);}
   modules(24,SELF,8,0);modules(32,SELF,24,0);modules(40,SELF,7,0);
   rec[5]=!!FreeLibrary(d);
   rec[6]=GetModuleHandleA("myqa.dll");
 }
 modules(48,SELF,24,0);modules(56,0,24,0);modules(64,0x45678,24,0);
 modules(72,SELF,8,1);modules(80,SELF,8,2);
 SetLastError(0);rec[88]=!!QueryUnbiasedInterruptTime(0);rec[89]=GetLastError();
 SetLastError(0);QueryUnbiasedInterruptTimePrecise(0);rec[90]=GetLastError();
 rec[91]=QueryPerformanceFrequency(rec+92);
 rec[93]=110+seed[1]%33;rec[94]=260+seed[2]%65;
 sample(96);Sleep((U)rec[93]);sample(102);Sleep((U)rec[94]);sample(108);
 H last=0;for(U i=0;i<64;i++){H now=0;QueryUnbiasedInterruptTimePrecise(&now);if(now>last)rec[114]++;if(now%10000)rec[115]++;if(now<last)rec[116]++;last=now;}
 U n=0;H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,rec,sizeof rec,&n,0)||n!=sizeof rec||!CloseHandle(f))ExitProcess(83);
 ExitProcess(0);
}
