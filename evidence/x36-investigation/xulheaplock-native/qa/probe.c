#include "prefix.h"
API H CreateThread(void*,H,U(*)(void*),void*,U,U*);
API U WaitForSingleObject(H,U);
API H GetProcessHeap(void);
API H HeapCreate(U,H,H);
API U HeapDestroy(H);
API U HeapLock(H);
API U HeapUnlock(H);
API B* HeapAlloc(H,U,H);
API U HeapFree(H,U,B*);
API H HeapSize(H,U,B*);
static const B seed[128]={
#include "seed.h"
};
static U out[512],n;
static H pools[3];
static volatile U ready,go,inside,completed;
#define add(v) out[n++]=(U)(v)
static U worker(void*p){
 U j=(U)(H)p;
 U *row=out+96+j*16;
 H a=pools[j],b=pools[j==0?1:0];
 ready=1;
 for(U i=0;i<2000&&!go;i++)Sleep(5);
 if(!go)return 78;
 SetLastError(199);row[0]=!!HeapUnlock(a);row[1]=GetLastError();
 B*q=HeapAlloc(b,8,128);
 row[2]=!!q;
 if(q){
  for(U i=0;i<128;i++){q[i]=seed[i]^j;((B*)(out+160+j*64))[i]=q[i];}
  row[3]=HeapSize(b,0,q)>=128;row[4]=!!HeapFree(b,0,q);
 }
 inside=1;
 B*r=HeapAlloc(a,8,128);completed=1;
 row[5]=!!r;
 if(r){
  U z=0;
  for(U i=0;i<128;i++){z|=r[i];r[i]=seed[127-i]^j;((B*)(out+192+j*64))[i]=r[i];}
  row[6]=z;row[7]=HeapSize(a,0,r)>=128;row[8]=!!HeapFree(a,0,r);
 }
 return 0;
}
void entry(void){
 InitCommonControls();
 pools[0]=HeapCreate(0,65536,0);pools[1]=HeapCreate(0,65536,0);pools[2]=GetProcessHeap();
 add(!!pools[0]&&!!pools[1]&&!!pools[2]&&pools[0]!=pools[1]&&pools[0]!=pools[2]&&pools[1]!=pools[2]);
 if(!out[0])ExitProcess(74);
 for(U j=0;j<3;j++){
  ready=go=inside=completed=0;
  H thread=CreateThread(0,0,worker,(void*)(H)j,0,0);
  add(!!thread);
  for(U i=0;i<600&&!ready;i++)Sleep(5);
  add(ready);
  H a=pools[j];
  add(!!HeapLock(a));add(!!HeapLock(a));
  B*own=HeapAlloc(a,0,250);
  add(!!own);if(own){own[0]=127;own[249]=29;}
  go=1;
  for(U i=0;i<600&&!inside;i++)Sleep(5);
  add(inside);Sleep(140);add(completed);
  add(!!HeapUnlock(a));Sleep(180);add(completed);
  add(own&&own[0]==127&&own[249]==29);add(own&&HeapFree(a,0,own));
  add(!!HeapUnlock(a));add(WaitForSingleObject(thread,5000));add(completed);add(!!CloseHandle(thread));
 }
 add(!!HeapDestroy(pools[0]));add(!!HeapLock(pools[0]));add(GetLastError());
 add(!!HeapUnlock(pools[0]));add(GetLastError());add(!!HeapDestroy(pools[1]));
 add(!!HeapLock(0));add(GetLastError());
 out[95]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
