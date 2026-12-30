#include "prefix.h"
typedef struct {volatile H internal,high;U lo,hi;H event;} O;
typedef struct {H status,n;} IOSB;
API H CreateEventW(void*,U,U,const W*);
API U SetEvent(H);
API H CreateNamedPipeW(const W*,U,U,U,U,U,U,void*);
API U ConnectNamedPipe(H,O*);
API U GetOverlappedResultEx(H,O*,U*,U,U);
API U CancelIo(H);
API U NtCancelIoFileEx(H,const O*,IOSB*);
API U WaitForSingleObject(H,U);
API H CreateThread(void*,H,U(*)(void*),void*,U,U*);
API U GetTickCount(void);
API U GetCurrentThreadId(void);
static B seed[128]={
#include "seed.h"
};
static U out[512],n;static H pipe,notify,go,client; static O ctx,wrong;static IOSB status;
#define PIPE L"\\\\.\\pipe\\QA36Local"
#define add(x) do{U val=(U)(x);out[n++]=val;}while(0)
#define bad(x) do{SetLastError(0);add(x);add(GetLastError());}while(0)
static U worker(void*p){
 out[256]=GetCurrentThreadId()!=(U)(H)p;
 out[257]=CancelIo(pipe);
 SetEvent(notify);
 if(WaitForSingleObject(go,10000))return 1;
 Sleep(95);
 client=CreateFileW(PIPE,0xc0000000,0,0,3,0,0);
 out[258]=client!=~(H)0;
 if(out[258])out[259]=WriteFile(client,seed,128,out+260,0);
 return 0;
}
static void begin(void){
 bad(ConnectNamedPipe(pipe,&ctx));add(ctx.internal);add(WaitForSingleObject(ctx.event,0));
}
static void stopped(void){
 U size=888;
 add(WaitForSingleObject(ctx.event,4000));add(ctx.internal);
 bad(GetOverlappedResultEx(pipe,&ctx,&size,50,0));
 add(NtCancelIoFileEx(pipe,&ctx,&status));
}
void entry(void){
 InitCommonControls();
 pipe=CreateNamedPipeW(PIPE,0x40000003,0,1,512,512,0,0);
 ctx.event=CreateEventW(0,1,1,0);go=CreateEventW(0,1,0,0);notify=CreateEventW(0,1,0,0);
 add(pipe!=~(H)0);add(ctx.event&&go&&notify);
 U size=888;
 begin();
 bad(GetOverlappedResultEx(pipe,&ctx,&size,0,0));
 U start=GetTickCount();bad(GetOverlappedResultEx(pipe,&ctx,&size,45,0));out[300]=GetTickCount()-start;add(ctx.internal);add(WaitForSingleObject(ctx.event,0));
 add(CancelIo(pipe));stopped();
 begin();
 add(NtCancelIoFileEx(pipe,&wrong,&status));add(ctx.internal);add(WaitForSingleObject(ctx.event,0));
 add(NtCancelIoFileEx(pipe,&ctx,&status));add(status.status);add(status.n);stopped();
 begin();
 U tid=0;H t=CreateThread(0,0,worker,(void*)(H)GetCurrentThreadId(),0,&tid);
 if(!t||WaitForSingleObject(notify,10000))ExitProcess(81);
 add(ctx.internal);add(WaitForSingleObject(ctx.event,0));
 start=GetTickCount();SetEvent(go);
 U done=GetOverlappedResultEx(pipe,&ctx,&size,6500,0);out[301]=GetTickCount()-start;
 add(done);add(ctx.internal);add(size);add(WaitForSingleObject(ctx.event,0));
 if(WaitForSingleObject(t,10000))ExitProcess(83);
 add(CloseHandle(t));
 if(done&&out[259]){add(ReadFile(pipe,out+128,128,&size,0));add(size);}
 add(CancelIo(pipe));add(NtCancelIoFileEx(pipe,0,&status));add(ctx.internal);
 bad(GetOverlappedResultEx(pipe,0,&size,0,0));
 add(CloseHandle(client));add(CloseHandle(pipe));
 bad(CancelIo(pipe));bad(GetOverlappedResultEx(pipe,&ctx,&size,0,0));add(NtCancelIoFileEx(pipe,0,&status));
 add(CloseHandle(ctx.event));add(CloseHandle(go));add(CloseHandle(notify));
 out[511]=n;
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(f,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(f))ExitProcess(82);
 ExitProcess(0);
}
