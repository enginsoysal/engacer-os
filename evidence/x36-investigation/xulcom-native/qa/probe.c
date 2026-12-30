#include "prefix.h"
typedef struct {U a;W b,c;B tail[8];} G;
#define STD(x) {x,0,0,{0xc0,0,0,0,0,0,0,0x46}}
static const G unk=STD(0),shell=STD(0x21401),link=STD(0x214f9),custom=STD(0x9876def0),bad=STD(0x9876def1);
static const G marker={0x94ea2b94,0xe9cc,0x49e0,{0xc0,0xff,0xee,0x64,0xca,0x8f,0x5b,0x90}};
static const G refiid={0xc03f6a43,0x65a4,0x9818,{0x98,0x7e,0xe0,0xb8,0x10,0xd2,0xa6,0xf2}};
API U CoIncrementMTAUsage(H*);API U CoDecrementMTAUsage(H);
API U CoGetApartmentType(U*,U*);API U RoGetAgileReference(U,const G*,void*,void**);
API U CoInitializeEx(void*,U);API void CoUninitialize(void);API U CoCreateInstance(const G*,void*,U,const G*,void**);
API H CreateThread(void*,H,U(*)(void*),void*,U,U*);
API U WaitForSingleObject(H,U);API U GetCurrentThreadId(void);
static const B seed[128]={
#include "seed.h"
};
typedef struct Obj{void**v;U refs,agile,called,owner,queries;} Obj;
static int eq(const G*a,const G*b){for(int i=0;i<16;i++)if(((const B*)a)[i]!=((const B*)b)[i])return 0;return 1;}
static U plus(Obj*o){return ++o->refs;}
static U minus(Obj*o){return --o->refs;}
static U ask(Obj*o,const G*iid,void**p){*p=0;if(eq(iid,&marker))o->queries++;if(eq(iid,&unk)||eq(iid,&custom)||(o->agile&&eq(iid,&marker))){*p=o;plus(o);return 0;}return 0x80004002;}
static U invoke(Obj*o,U input){o->called++;o->owner=GetCurrentThreadId();return input*43+seed[96];}
static void*vt[]={ask,plus,minus,invoke};
static Obj yes={vt,1,1},no={vt,1,0};
typedef U(*QI)(void*,const G*,void**);
typedef U(*Rel)(void*);
#define func(o,i,T) ((T)((Obj*)o)->v[i])
#define drop(o) func(o,2,Rel)(o)
static U out[512],n;static H a,b;static void*ref;static U tid;
#define add(x) do{U val=(U)(x);out[n++]=val;}while(0)
static void apt(U kind){
 U t=99,q=99;add(CoGetApartmentType(&t,&q));
 if(kind==1){add(t);add(q);}else if(kind==2){add(t);add(q);}
}
static U worker(void*p){
 U me=GetCurrentThreadId();add(me!=0);
 apt(1);add(CoDecrementMTAUsage(b));apt(1);
 void*x=0;if(ref){add(func(ref,3,QI)(ref,&custom,&x));add(x==&yes);if(x){
  add(func(x,3,U(*)(void*,U))(x,seed[17]));add(yes.owner==me);drop(x);
 }x=(void*)1;add(func(ref,3,QI)(ref,&bad,&x));add(x==0);}
 return p==ref?0:1;
}
void entry(void){
 InitCommonControls();
 apt(0);add(CoIncrementMTAUsage(&a));add(CoIncrementMTAUsage(&b));add(a&&b&&a!=b);apt(1);
 void*x=0;add(CoCreateInstance(&shell,0,1,&link,&x));add(x!=0);
 if(x){W buf[32]={0};add(func(x,11,U(*)(void*,const W*))(x,L"Probe"));add(func(x,10,U(*)(void*,W*,int))(x,buf,32));
  U ok=1;for(int i=0;i<6;i++)if(buf[i]!=L"Probe"[i])ok=0;add(ok);add(drop(x));}
 x=(void*)1;add(RoGetAgileReference(0,&custom,&no,&x));add(!x);add(no.refs);add(no.queries>0);
 add(RoGetAgileReference(0,&custom,&yes,&ref));add(ref!=0);add(yes.refs>1);add(yes.queries>0);
 if(ref){for(int i=0;i<3;i++){x=0;add(func(ref,0,QI)(ref,i==0?&unk:i==1?&refiid:&bad,&x));add(i==2?x==0:x==ref);if(x)drop(x);}}
 add(CoInitializeEx(0,2));apt(2);
 H thread=CreateThread(0,0,worker,ref,0,&tid);
 if(!thread||WaitForSingleObject(thread,16000))ExitProcess(81);
 add(CloseHandle(thread));add(yes.called);add(yes.owner!=GetCurrentThreadId()&&yes.owner==tid);
 apt(2);add(CoDecrementMTAUsage(b));CoUninitialize();apt(1);
 if(ref)add(drop(ref));
 add(yes.refs);add(CoDecrementMTAUsage(a));apt(0);add(CoDecrementMTAUsage(a));
 out[511]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
