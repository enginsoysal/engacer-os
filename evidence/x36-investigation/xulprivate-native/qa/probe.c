#include "prefix.h"
API U CreatePrivateObjectSecurityEx(void*,void*,void**,void*,U,U,H,U*);
API U DestroyPrivateObjectSecurity(void**);
struct sid{B rev,n,auth[6];U sub;};
struct ace{B kind,flags;W size;U mask;struct sid sid;};
struct acl{B rev,pad;W size,n,z;struct ace ace[3];};
struct sd{B rev,pad;W ctrl;void*owner,*group,*sacl,*acl;};
_Static_assert(sizeof(struct sd)==40&&sizeof(struct ace)==20,"sdk");
static const B seed[128]={
#include "seed.h"
};
static U out[512],n;
#define add(x) do{U val=(U)(x);out[n++]=val;}while(0)
static struct sid id(U i){struct sid x={1,1,{0,0,0,0,0,5},i};return x;}
void entry(void){
 InitCommonControls();
 struct sid owner=id(500+seed[1]),group=id(1000+seed[5]);
 struct acl ca={2,0,28,1,0,{{1,0,20,0x40000000,id(2000+seed[2])}}};
 struct acl pa={2,0,68,3,0,{{0,3,20,0x80000000,id(3000+seed[4])},{0,2,20,0x20000000,id(4000+seed[9])},{0,0,20,0x10000000,id(5000+seed[10])}}};
 struct sd c={1,0,4,&owner,&group,0,&ca},p={1,0,4,&group,&owner,0,&pa};
 U map[4]={0x120089,0x120116,0x1200a0,0x1f01ff};void*o=0;
 add(CreatePrivateObjectSecurityEx(&p,&c,&o,0,0,0x19,0,map));add(!!o);
 if(o){
  U *h=o;
  U sz=20;for(U i=1;i<=4;i++)if(h[i]){U q=h[i]+(i<3?12:((W*)((B*)o+h[i]))[1]);if(q>sz)sz=q;}
  add(sz);if(sz<256)for(U i=0;i<sz;i++)((B*)(out+64))[i]=((B*)o)[i];
  add(DestroyPrivateObjectSecurity(&o));add(!o);
 }
 ca.rev=0;o=0;SetLastError(0);add(CreatePrivateObjectSecurityEx(&p,&c,&o,0,0,0x19,0,map));add(GetLastError());add(!o);
 out[511]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
