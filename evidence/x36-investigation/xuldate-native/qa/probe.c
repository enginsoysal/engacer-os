#include "prefix.h"
API int GetDateFormatA(U,U,const W*,const char*,B*,int);
API int GetDateFormatEx(const W*,U,const W*,const W*,W*,int,const W*);
API int GetTimeFormatA(U,U,const W*,const char*,B*,int);
API int GetTimeFormatEx(const W*,U,const W*,const W*,W*,int);
struct Test{U t,inv,wide,flags;W date[8];const char*a;const W*b;};
static const struct Test cases[]={
#include "cases.h"
};
#define N (sizeof cases/sizeof cases[0])
static U results[N][103];
static W buf[100];
static U call(const struct Test*c,U n,U *err,U *bad,U *dest){
 U rc;B*p=(B*)(buf+1);for(U j=0;j<100;j++)buf[j]=0xa7a7;
 W*b=n?buf+1:0;B*a=n?p:0;U id=c->inv?127:1033;const W*name=c->inv?L"":L"en-US";
 SetLastError(0);
 if(c->t)rc=c->wide?GetTimeFormatEx(name,c->flags,c->date,c->b,b,n):GetTimeFormatA(id,c->flags,c->date,c->a,a,n);
 else rc=c->wide?GetDateFormatEx(name,c->flags,c->date,c->b,b,n,0):GetDateFormatA(id,c->flags,c->date,c->a,a,n);
 if(!rc)*err=GetLastError();
 if(buf[0]!=0xa7a7)*bad|=1;
 for(U j=n*(c->wide+1);j<198;j++)if(p[j]!=0xa7)*bad|=2;
 if(rc&&dest)for(U j=0;j<rc&&j<96;j++)dest[j]=c->wide?buf[j+1]:p[j];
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

