#include "prefix.h"
API U RegOpenKeyExW(H,const W*,U,U,H*);
API U RegSetKeyValueW(H,const W*,const W*,U,const void*,U);
API U RegNotifyChangeKeyValue(H,U,U,H,U);
API U RegCloseKey(H);
API H CreateEventW(void*,U,U,const W*);
API U SetEvent(H);
API U WaitForSingleObject(H,U);
API H CreateThread(void*,H,U(*)(void*),void*,U,U*);
API U GetCurrentThreadId(void);
API U GetTickCount(void);
static B seed[128]={
#include "seed.h"
};
static U out[512],n;static H root,event,gate;
#define HK 0x80000001
#define A L"Software\\Notify\\Mon"
#define C A L"\\Leaf"
#define D A L"\\New"
#define N L"Software\\Notify\\Month"
#define add(x) do{U val=(U)(x);out[n++]=val;}while(0)
static U put(const W*path,U offset){return RegSetKeyValueW(HK,path,L"Field",3,seed+offset,71);}
static U worker(void*p){
 U j=(U)(H)p;out[128+j]=GetCurrentThreadId();
 if(j==2){
  SetEvent(gate);
  out[140]=RegNotifyChangeKeyValue(root,0,4,0,0);
 }else out[132+j]=RegNotifyChangeKeyValue(root,0,4|(j?0x10000000:0),event,1);
 return 0;
}
static void thread(U j){
 U tid=0;H t=CreateThread(0,0,worker,(void*)(H)j,0,&tid);
 if(!t)ExitProcess(81);
 if(j==2){
  add(WaitForSingleObject(gate,5000));
  add(WaitForSingleObject(t,90));add(put(N,15));add(WaitForSingleObject(t,90));
  add(put(A,16));
 }
 add(WaitForSingleObject(t,5000));add(out[128+j]==tid&&tid!=GetCurrentThreadId());add(CloseHandle(t));
}
#define listen(recurse,f) add(RegNotifyChangeKeyValue(root,recurse,f,event,1))
#define poll() add(WaitForSingleObject(event,60))
#define signaled() add(WaitForSingleObject(event,3000))
void entry(void){
 InitCommonControls();
 H ro=0;event=CreateEventW(0,0,0,0);gate=CreateEventW(0,0,0,0);
 add(event&&gate);add(put(A,0));add(put(C,1));add(put(N,2));
 add(RegOpenKeyExW(HK,A,0,1,&ro));add(RegNotifyChangeKeyValue(ro,0,4,event,1));add(RegCloseKey(ro));
 add(RegOpenKeyExW(HK,A,0,16,&root));
 listen(0,2);listen(0,8);
 listen(0,4);listen(0,4);poll();add(put(N,3));poll();add(put(C,4));poll();add(put(A,5));signaled();add(put(A,6));poll();
 listen(0,1);add(put(A,7));poll();add(put(D,8));signaled();
 listen(1,4);add(put(N,9));poll();add(put(C,10));signaled();
 listen(0,4);add(RegCloseKey(root));signaled();
 add(RegOpenKeyExW(HK,A,0,16,&root));
 thread(0);signaled();thread(1);poll();add(put(A,11));signaled();thread(2);
 add(RegCloseKey(root));add(CloseHandle(gate));add(CloseHandle(event));out[511]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
