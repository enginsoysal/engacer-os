#include "prefix.h"
API U GetCurrentThreadId(void);
typedef U (*cb)(U,void*,U*,void*);
struct reg{const B*g;H h;};
API U RegisterTraceGuidsW(cb,void*,const B*,U,struct reg*,const W*,const W*,H*);
API H GetTraceLoggerHandle(void*);
API U TraceEvent(H,void*);
API U UnregisterTraceGuids(H);
static const B seed[128]={
#include "seed.h"
};
struct header{W size,marker;U version,tid,pid;H stamp;B guid[16];U client,flags;};
struct field{const B*ptr;U len,type;};
_Static_assert(sizeof(struct header)==48 && sizeof(struct field)==16,"SDK");
static struct {struct header h;B data[36];} a;
static struct {struct header h;struct field m[3];} b;
static U out[512],n,enabled,dis;
static H session;
#define add(x) do{U val=(U)(x);out[n++]=val;}while(0)
static U recv(U why,void*ctx,U*len,void*data){
 if(why==5){dis++;return 0;}
 enabled++;
 out[64]=why;out[65]=ctx==&a;out[66]=len&&*len>=48;
 if(data&&out[66]){
  B*p=data;U bad=0;
  for(U i=0;i<16;i++)bad+=seed[i]!=p[24+i];
  out[67]=bad==0;
  session=GetTraceLoggerHandle(data);
  out[68]=session!=0&&session!=~(H)0;out[69]=session==*(H*)(p+8);
 }
 return 0;
}
void entry(void){
 InitCommonControls();
 H reg=0;struct reg r={seed+16,0};add(GetCurrentProcessId());add(GetCurrentThreadId());
 add(RegisterTraceGuidsW(recv,&a,seed,1,&r,0,0,&reg));add(enabled);add(!!reg);add(reg!=session);
 a.h.size=84;a.h.version=0x12340532;a.h.tid=45212;a.h.pid=49211;a.h.flags=0x20000;
 for(U i=0;i<16;i++)a.h.guid[i]=r.g[i];
 for(U i=0;i<36;i++)a.data[i]=seed[50+i];
 b.h=a.h;b.h.version=0x23450533;b.h.flags|=0x100000;b.h.size=96;
 b.m[0]=(struct field){seed,127,0};b.m[1]=(struct field){seed+23,97,0};b.m[2]=(struct field){seed+5,91,0};
 add(TraceEvent(session,&a));add(TraceEvent(session,&b));
 b.h.size=47;add(TraceEvent(session,&b));
 add(UnregisterTraceGuids(reg));add(TraceEvent(session,&a));add(UnregisterTraceGuids(reg));add(dis);
 out[511]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
