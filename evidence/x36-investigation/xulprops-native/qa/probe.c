#include "prefix.h"
typedef struct {U g[4],id;} Key;
typedef struct {H vt;H value;H pad;} PV;
typedef struct Store Store;
typedef struct {
 U (*qi)(Store*,const U*,void**);
 U (*ref)(Store*);U (*release)(Store*);
 U (*count)(Store*,U*);U (*key)(Store*,U,Key*);
 U (*get)(Store*,const Key*,PV*);U (*set)(Store*,const Key*,const PV*);
 U (*commit)(Store*);
} Table;
struct Store{Table*t;};
API U PSCreateMemoryPropertyStore(const U*,void**);
API U PropVariantToString(const PV*,W*,U);
API int VariantCompare(const PV*,const PV*);
API U PropVariantClear(PV*);
API W* SysAllocString(const W*);
API void SysFreeString(W*);
static const U iid[]={0x886d8eeb,0x44468cf2,0xbacd028d,0x99cfbd1d};
static const U unk[]={0,0,0xc0,0x46000000};
static const U wrong[]={0x55119101,0,0xc0,0x46000000};
static Key key={{0x55cc8137,3,7,1},43},other={{0x55cc8137,3,7,1},44};
static U out[512],n;
static void add(U u){out[n++]=u;}
static void count(Store*s){U c=0xffff;add(s->t->count(s,&c));add(c);}
static void at(Store*s,U i){Key k={{0,0,0,0},0};U hr=s->t->key(s,i,&k);add(hr);if(!hr){add(k.g[0]);add(k.id);}}
static void text(PV p,U cap){
 W t[32]={0};t[0]=0x1234;t[cap+1]=0x3261;
 add(PropVariantToString(&p,t+1,cap));add(t[0]);add(t[cap+1]);
 U seen=0;for(U i=1;i<=16;i++){add(i<=cap&&!seen?t[i]:0);if(!t[i])seen=1;}
}
static void get(Store*s,Key*k){
 PV x={0,0,0};add(s->t->get(s,k,&x));add(x.vt&65535);
 if((x.vt&65535)==8||(x.vt&65535)==31){
  W*str=(W*)x.value;
  for(U i=0;i<8;i++){if(str&&*str)add(*str++);else add(0);}
 }else add((U)x.value);
 add(PropVariantClear(&x));add(x.vt&65535);
}
static void compare(PV x,PV y){int r=VariantCompare(&x,&y);add(r<0?-1:r>0);}
#ifdef HOST
__declspec(dllexport)
#endif
U* run(void){
 Store*a=0,*b=0;void*q=0;
 add(PSCreateMemoryPropertyStore(iid,(void**)&a));
 add(PSCreateMemoryPropertyStore(iid,(void**)&b));
 if(!a||!b)return out;
 add(a!=b);count(a);count(b);get(a,&key);
 add(a->t->qi(a,unk,&q));void *second=0;if(!q||((Store*)q)->t->qi(q,unk,&second))return out;add(q==second);((Store*)second)->t->release(second);
 if(q)add(((Store*)q)->t->release(q));
 q=0;add(a->t->qi(a,wrong,&q));add(!q);
 PV v={3,(U)-37,0},u={19,4200000001u,0},e={0,0,0},yes={11,65535,0},no={11,0,0};
 add(a->t->set(a,&key,&v));count(a);count(b);
 add(a->t->commit(a));get(a,&key);at(a,0);at(a,5);
 W name[]=L"M\u03a9xy";
 PV w={31,(H)name,0};add(a->t->set(a,&key,&w));name[0]='Z';
 add(a->t->commit(a));count(a);get(a,&key);get(a,&key);
 W*s=SysAllocString(L"Test7");
 PV t={8,(H)s,0};add(a->t->set(a,&other,&t));
 if(s){s[0]='P';SysFreeString(s);}
 add(a->t->commit(a));count(a);get(a,&other);at(a,1);
 add(b->t->set(b,&key,&yes));add(b->t->commit(b));get(b,&key);
 add(a->t->set(a,&key,&e));add(a->t->commit(a));count(a);get(a,&key);get(a,&other);count(b);
 text(v,20);text(u,20);text(yes,20);text(no,20);text(w,20);text(w,3);text(v,2);text(e,7);
 PV x={3,43,0},y={3,42,0};
 compare(x,y);compare(y,x);compare(x,x);compare(yes,no);compare(no,yes);
 W*sa=SysAllocString(L"alpha");W*sb=SysAllocString(L"beta");
 PV p={8,(H)sa,0},r={8,(H)sb,0};compare(p,r);compare(r,p);compare(r,r);text(p,20);SysFreeString(sa);SysFreeString(sb);
 add(a->t->release(a));get(b,&key);add(b->t->release(b));
 add(PSCreateMemoryPropertyStore(wrong,&q));add(!q);
 out[511]=n;return out;
}
#ifndef HOST
void entry(void){InitCommonControls();run();
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U written=0;
 if(!WriteFile(f,out,sizeof out,&written,0)||written!=sizeof out||!CloseHandle(f))ExitProcess(82);
 ExitProcess(0);}
#endif


