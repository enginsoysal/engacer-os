#include "prefix.h"
typedef struct {U digits,zero,group;const W *decimal,*thousand;U neg;} NF;
typedef struct {U digits,zero,group;const W *decimal,*thousand;U neg,pos;const W*symbol;} CF;
_Static_assert(sizeof(NF)==40&&sizeof(CF)==48,"layouts");
API int GetNumberFormatEx(const W*,U,const W*,const NF*,W*,int);
API int GetCurrencyFormatEx(const W*,U,const W*,const CF*,W*,int);
struct Test{U money,inv;const W*src;U custom,d,z,g,neg,pos;};
static const struct Test cases[]={
#include "cases.h"
};
#define N (sizeof cases/sizeof cases[0])
static U results[N][103];
static W buf[100];
static U call(const struct Test*c,U n,U *err,U *bad,U *dest){
 U rc;for(U j=0;j<100;j++)buf[j]=0xa7a7;
 W*b=n?buf+1:0;const W*name=c->inv?L"":L"en-US";
 NF nf={c->d,c->z,c->g,L"\u00b7",L"\u202f",c->neg};
 CF cf={c->d,c->z,c->g,L"\u00b7",L"\u202f",c->neg,c->pos,L"\u20ac"};
 SetLastError(0);
 if(c->money)rc=GetCurrencyFormatEx(name,0,c->src,c->custom?&cf:0,b,n);
 else rc=GetNumberFormatEx(name,0,c->src,c->custom?&nf:0,b,n);
 if(!rc)*err=GetLastError();
 if(buf[0]!=0xa7a7)*bad|=1;
 for(U j=n+1;j<100;j++)if(buf[j]!=0xa7a7)*bad|=2;
 if(rc&&dest)for(U j=0;j<rc&&j<96;j++)dest[j]=buf[j+1];
 return rc;
}
void entry(void){
 InitCommonControls();
 for(U i=0;i<N;i++){
  const struct Test*c=&cases[i];U*r=results[i];
  r[0]=call(c,0,r+1,r+6,0);
  U cap=(r[0]&&r[0]<=95)?r[0]:95;
  r[2]=call(c,cap,r+3,r+6,r+7);
  if(r[0]>1&&r[0]<=95)r[4]=call(c,r[0]-1,r+5,r+6,0);
 }
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,results,sizeof results,&count,0)||count!=sizeof results||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}

