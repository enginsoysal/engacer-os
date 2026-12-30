#include "prefix.h"
API H GlobalAlloc(U,H);
API H GlobalReAlloc(H,H,U);
API B*GlobalLock(H);
API U GlobalUnlock(H);
API H GlobalHandle(void*);
API H GlobalFree(H);
API H GlobalSize(H);
API U GlobalFlags(H);
static const B seed[128]={
#include "seed.h"
};
static U out[1024],n;
#define add(v) out[n++]=(U)(v)
void entry(void){
 InitCommonControls();
 H movable=GlobalAlloc(0x42,512),fixed=GlobalAlloc(0x40,512);
 H guard=GlobalAlloc(0x40,1024);
 add(!!movable&&!!fixed&&!!guard);
 if(!guard||!fixed||!movable)ExitProcess(74);
 B *neighbor=(B*)guard;for(U i=0;i<1024;i++)neighbor[i]=seed[i%128]^i;
 for(U j=0;j<2;j++){
  H a=j?fixed:movable; H orig=GlobalSize(a);add(orig>=512&&orig<65536);
  B *p=GlobalLock(a);add(!!p);if(!p)break;
  add(GlobalHandle(p)==a);add(GlobalFlags(a));add(j?(H)p==a:(H)p!=a);
  for(U i=0;i<512;i++)p[i]=(B)(seed[(i+j*25)&127]+i*39+j*11);
  GlobalUnlock(a);
  add(!GlobalReAlloc(a,~(H)0,0x42));add(GetLastError());add(GlobalSize(a)==orig);
  B *q=GlobalLock(a);add(p==q);if(!q)break;
  for(U i=0;i<512;i++)((B*)(out+128+j*384))[i]=q[i];
  GlobalUnlock(a);
  H big=GlobalReAlloc(a,131071,0x42);add(!!big);if(!big)break;
  add(GlobalSize(big)>=131071);q=GlobalLock(big);add(!!q);if(!q)break;
  add(GlobalHandle(q)==big);add(j?(H)q==big:a==big);
  add(p!=q);
  for(U i=0;i<512;i++)((B*)(out+256+j*384))[i]=q[i];
  U any=0;for(U i=(U)orig;i<131071;i++)any|=q[i];add(any);
  q[131070]=0x92;add(q[131070]);GlobalUnlock(big);
  H small=GlobalReAlloc(big,231,2);
  add(!!small);if(!small)break;
  add(GlobalSize(small)>=231);q=GlobalLock(small);add(!!q);if(!q)break;
  for(U i=0;i<231;i++)((B*)(out+384+j*64))[i]=q[i];
  GlobalUnlock(small);
  for(U cycle=0;cycle<3;cycle++){
   H prior=GlobalSize(small),want=8307+cycle*16723;
   H grown=GlobalReAlloc(small,want,0x42);add(!!grown);if(!grown)break;
   q=GlobalLock(grown);if(!q)break;
   any=0;for(U i=0;i<231;i++)any|=q[i]^(B)(seed[(i+j*25)&127]+i*39+j*11);
   for(U i=(U)prior;i<want;i++)any|=q[i];
   add(any);q[want-1]=122;GlobalUnlock(grown);
   small=GlobalReAlloc(grown,231,2);add(!!small);if(!small)break;
   any=0;for(U i=0;i<1024;i++)any|=neighbor[i]^(B)(seed[i%128]^i);
   add(any);
  }
  if(!j){
   H disc=GlobalReAlloc(small,0,2);add(disc==small);
   add(GlobalSize(disc));add(GlobalFlags(disc));add(!GlobalLock(disc));add(GetLastError());
   H live=GlobalReAlloc(disc,4301,0x42);add(live==disc);
   add(GlobalSize(live)>=4301);q=GlobalLock(live);add(!!q);if(!q)break;
   any=0;for(U i=0;i<4301;i++)any|=q[i];add(any);add(GlobalHandle(q)==live);GlobalUnlock(live);
   add(!GlobalFree(live));add(!GlobalReAlloc(live,128,2));add(GetLastError());
  }else add(!GlobalFree(small));
 }
 for(U i=0;i<1024;i++)((B*)(out+768))[i]=neighbor[i];
 add(!GlobalFree(guard));out[127]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
