#include "prefix.h"
typedef void(*OnWait)(void*,void*,H,U);
typedef void(*OnWork)(void*,void*);
API H CreateThreadpoolWait(OnWait,void*,const void*);
API void SetThreadpoolWait(H,H,const long long*);
API void CloseThreadpoolWait(H);
API void WaitForThreadpoolWaitCallbacks(H,U);
API U TrySubmitThreadpoolCallback(OnWork,void*,const void*);
API H CreateEventW(void*,U,U,const W*);
API U SetEvent(H);
API U WaitForSingleObject(H,U);
API H CreateThread(void*,H,U(*)(void*),void*,U,U*);
API U GetCurrentThreadId(void);
API U GetTickCount(void);
static B seed[128]={
#include "seed.h"
};
static U out[256],n,mainId;
static volatile U calls,work,finished;
static H h,e,delivered,gate,started;
#define add(v) out[n++]=(U)(v)
#define bad(v) do{SetLastError(0);add(v);add(GetLastError());}while(0)
static void fire(void*instance,void*context,H obj,U result){
 U i=calls++;if(i>=4)return;
 U *row=out+96+i*10;
 row[0]=!!instance;row[1]=context==seed;row[2]=h==obj;row[3]=result;
 row[4]=GetCurrentThreadId();row[5]=GetCurrentThreadId()!=mainId;
 if(context==seed)row[6]=((B*)context)[i*19];
 SetEvent(delivered);
 if(i==2){row[7]=WaitForSingleObject(gate,5000);finished=1;}
}
static void simple(void*instance,void*context){
 out[144]=!!instance;out[145]=context==seed+7;out[146]=GetCurrentThreadId();out[147]=GetCurrentThreadId()!=mainId;
 if(context==seed+7)out[148]=*(B*)context;
 work++;SetEvent(delivered);
}
static U waiter(void*unused){
 (void)unused;SetEvent(started);WaitForThreadpoolWaitCallbacks(h,0);out[151]=finished;return 0;
}
void entry(void){
 InitCommonControls();mainId=GetCurrentThreadId();add(mainId);
 e=CreateEventW(0,0,0,0);delivered=CreateEventW(0,0,0,0);started=CreateEventW(0,0,0,0);gate=CreateEventW(0,0,0,0);
 add(e&&delivered&&started&&gate);
 bad(CreateThreadpoolWait(0,0,0));bad(CreateThreadpoolWait(fire,seed,seed));
 bad(TrySubmitThreadpoolCallback(0,0,0));bad(TrySubmitThreadpoolCallback(simple,seed,seed));
 add(TrySubmitThreadpoolCallback(simple,seed+7,0));add(WaitForSingleObject(delivered,5000));add(work);
 h=CreateThreadpoolWait(fire,seed,0);add(!!h);if(!h)ExitProcess(74);
 SetThreadpoolWait(h,e,0);add(SetEvent(e));add(WaitForSingleObject(delivered,5000));
 WaitForThreadpoolWaitCallbacks(h,0);add(calls);
 add(SetEvent(e));add(WaitForSingleObject(delivered,165));add(WaitForSingleObject(e,0));add(calls);
 SetThreadpoolWait(h,e,0);Sleep(100);SetThreadpoolWait(h,0,0);WaitForThreadpoolWaitCallbacks(h,1);
 add(SetEvent(e));add(WaitForSingleObject(delivered,165));add(WaitForSingleObject(e,0));add(calls);
 long long due=-1850000;U begin=GetTickCount();SetThreadpoolWait(h,e,&due);add(WaitForSingleObject(delivered,5000));add(GetTickCount()-begin);add(calls);
 SetThreadpoolWait(h,e,0);add(SetEvent(e));add(WaitForSingleObject(delivered,5000));add(calls);
 H t=CreateThread(0,0,waiter,0,0,0);add(!!t);add(WaitForSingleObject(started,5000));
 add(WaitForSingleObject(t,180));add(finished);add(SetEvent(gate));add(WaitForSingleObject(t,5000));add(finished);add(CloseHandle(t));
 CloseThreadpoolWait(h);add(SetEvent(e));add(WaitForSingleObject(delivered,165));add(WaitForSingleObject(e,0));add(calls);
 add(CloseHandle(e));add(CloseHandle(started));add(CloseHandle(gate));add(CloseHandle(delivered));
 out[95]=n;
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(f,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(f))ExitProcess(82);
 ExitProcess(0);
}
