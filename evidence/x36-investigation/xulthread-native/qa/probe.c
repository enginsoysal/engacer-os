#include "prefix.h"
API H CreateThread(void*,H,U(*)(void*),void*,U,U*);
API H OpenThread(U,U,U);
API U TerminateThread(H,U);
API U GetThreadId(H);
API U GetProcessIdOfThread(H);
API U GetExitCodeThread(H,U*);
API U WaitForSingleObject(H,U);
static const B seed[128]={
#include "seed.h"
};
static U out[512],n;
#define add(x) do{U val=(U)(x);out[n++]=val;}while(0)
static volatile U a,b;
static U worker(void*p){
 volatile U*mark=p;*mark=1;Sleep(700);*mark=2;return 71;
}
static void run(volatile U*mark,U suspended,U code){
 U id=0,rc=0;H t=CreateThread(0,0,worker,(void*)mark,suspended,&id);
 add(!!t);add(id);if(!t||!id)ExitProcess(81);
 H own=OpenThread(0x100041,0,id),query=OpenThread(0x40,0,id);
 add(!!own&&!!query&&own!=t&&own!=query&&query!=t);add(CloseHandle(t));
 if(!suspended)for(U i=0;i<200&&!*mark;i++)Sleep(5);
 add(*mark);add(GetThreadId(own));add(GetThreadId(query));add(GetProcessIdOfThread(own));
 add(GetExitCodeThread(query,&rc));add(rc);
 add(TerminateThread(query,code+1));add(GetLastError());add(WaitForSingleObject(own,0));
 add(TerminateThread(own,code));add(WaitForSingleObject(own,1500));
 add(GetExitCodeThread(own,&rc));add(rc);add(GetExitCodeThread(query,&rc));add(rc);
 add(CloseHandle(query));add(CloseHandle(own));
}
void entry(void){
 InitCommonControls();
 add(GetCurrentProcessId());
 run(&a,4,0x231000+seed[5]);run(&b,0,0x435000+seed[7]);
 Sleep(900);add(a);add(b);out[511]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
