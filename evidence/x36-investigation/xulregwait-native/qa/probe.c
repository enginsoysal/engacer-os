#include "prefix.h"
typedef void(*OnWait)(void*,B);
API U RegisterWaitForSingleObject(H*,H,OnWait,void*,U,U);
API U UnregisterWait(H);
API U UnregisterWaitEx(H,H);
API H CreateWaitableTimerW(void*,U,const W*);
API U SetWaitableTimerEx(H,const long long*,int,void*,void*,void*,U);
API U CancelWaitableTimer(H);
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
static volatile U calls,finished;
static H h,e,delivered,gate,started,completion;
#define add(v) out[n++]=(U)(v)
#define bad(v) do{SetLastError(0);add(v);add(GetLastError());}while(0)
static void fire(void*context,B timed){
 U i=calls++;if(i>=9)return;
 U *row=out+96+i*10;
 row[0]=!!context;row[1]=timed;row[2]=GetCurrentThreadId();row[3]=GetCurrentThreadId()!=mainId;
 if(context)row[4]=*(B*)context;
 SetEvent(delivered);
 if(context==seed+3||context==seed+4){row[5]=WaitForSingleObject(gate,5000);finished=1;}
}
static U unregister_thread(void*unused){
 (void)unused;SetEvent(started);out[200]=UnregisterWaitEx(h,~(H)0);out[201]=finished;return 0;
}
static void apc(void*a,U l,U h){(void)a;(void)l;(void)h;out[202]++;}
static void post(void){add(SetEvent(e));add(WaitForSingleObject(delivered,5000));add(calls);}
static void not_taken(void){add(SetEvent(e));add(WaitForSingleObject(delivered,155));add(WaitForSingleObject(e,0));add(calls);}
void entry(void){
 InitCommonControls();
 mainId=GetCurrentThreadId();add(mainId);
 e=CreateEventW(0,0,0,0);delivered=CreateEventW(0,0,0,0);started=CreateEventW(0,0,0,0);gate=CreateEventW(0,0,0,0);completion=CreateEventW(0,0,0,0);
 add(e&&delivered&&started&&gate&&completion);
 add(RegisterWaitForSingleObject(&h,e,fire,seed,~0u,0));post();post();
 add(UnregisterWaitEx(h,~(H)0));bad(UnregisterWait(h));not_taken();
 add(RegisterWaitForSingleObject(&h,e,fire,seed+1,~0u,8));post();not_taken();add(UnregisterWait(h));
 U begin=GetTickCount();add(RegisterWaitForSingleObject(&h,e,fire,seed+2,180,8));add(WaitForSingleObject(delivered,5000));add(GetTickCount()-begin);add(calls);add(UnregisterWaitEx(h,~(H)0));
 add(RegisterWaitForSingleObject(&h,e,fire,seed+3,~0u,0));post();bad(UnregisterWaitEx(h,completion));
 add(WaitForSingleObject(completion,145));add(finished);add(SetEvent(gate));add(WaitForSingleObject(completion,5000));add(finished);not_taken();
 finished=0;
 add(RegisterWaitForSingleObject(&h,e,fire,seed+4,~0u,0));post();
 H t=CreateThread(0,0,unregister_thread,0,0,0);add(!!t);add(WaitForSingleObject(started,5000));
 add(WaitForSingleObject(t,160));add(finished);add(SetEvent(gate));add(WaitForSingleObject(t,5000));add(finished);add(CloseHandle(t));
 bad(UnregisterWaitEx(h,~(H)0));not_taken();
 H timer=CreateWaitableTimerW(0,0,0);add(!!timer);
 long long due=-2750000;
 bad(SetWaitableTimerEx(timer,&due,0,(void*)apc,0,0,0));bad(SetWaitableTimerEx(timer,&due,0,0,0,seed,0));
 begin=GetTickCount();add(SetWaitableTimerEx(timer,&due,0,0,0,0,0));add(WaitForSingleObject(timer,45));add(WaitForSingleObject(timer,5000));add(GetTickCount()-begin);add(WaitForSingleObject(timer,0));
 add(SetWaitableTimerEx(timer,&due,0,0,0,0,0));add(CancelWaitableTimer(timer));add(WaitForSingleObject(timer,400));add(CloseHandle(timer));
 add(CloseHandle(e));add(CloseHandle(started));add(CloseHandle(gate));add(CloseHandle(delivered));add(CloseHandle(completion));
 out[95]=n;
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(f,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(f))ExitProcess(82);
 ExitProcess(0);
}
