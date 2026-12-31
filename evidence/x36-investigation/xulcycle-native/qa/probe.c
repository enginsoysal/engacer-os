#include "prefix.h"
API H GetCurrentProcess(void);
API U QueryProcessCycleTime(H,H*);
API H CreateThread(void*,H,U(*)(void*),void*,U,U*);
API U WaitForSingleObject(H,U);
API U GetCurrentThreadId(void);
API U GetExitCodeThread(H,U*);
static const B seed[128]={
#include "seed.h"
};
static U out[512],n;
#define add(x) do{U val=(U)(x);out[n++]=val;}while(0)
#define addr(x) do{H ptr=(H)(x);add(ptr);add(ptr>>32);}while(0)
static void tick(H h){H t=0xaabbccddeeff1234ull;add(QueryProcessCycleTime(h,&t));addr(t);}
static U spin(U a){volatile U u=a;for(U i=0;i<2000000;i++)u=u*1664525u+1013904223u;return u;}
static U worker(void*p){
 add(GetCurrentThreadId());tick(GetCurrentProcess());
 add(spin(*(B*)p));tick(GetCurrentProcess());
 return 217;
}
void entry(void){
 InitCommonControls();
 H self=GetCurrentProcess();add(GetCurrentThreadId());tick(self);add(spin(seed[0]));tick(self);
 U tid=0,rc=0;H t=CreateThread(0,0,worker,(void*)(seed+47),0,&tid);
 if(!t||WaitForSingleObject(t,30000))ExitProcess(81);
 add(tid);tick(self);add(GetExitCodeThread(t,&rc));add(rc);add(CloseHandle(t));tick(self);
 SetLastError(0);tick(0x1234);add(GetLastError());
 out[511]=n;
 H target=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(target,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(target))ExitProcess(82);
 ExitProcess(0);
}
