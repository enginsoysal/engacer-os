#include "prefix.h"
#include "cases.h"
int _fltused=0;
API int *_errno(void);
typedef union { H u;double d; } D;
typedef union { U u;float f; } F;
static H row[2560];
API double acos(double);
API double acosh(double);
API double asin(double);
API double asinh(double);
API double atan(double);
API double atan2(double,double);
API double atanh(double);
API double cos(double);
API double cosh(double);
API double exp(double);
API double fmod(double,double);
API double log(double);
API double log2(double);
API double sin(double);
API double sinh(double);
API double sqrt(double);
API float sqrtf(float);
API double tan(double);
API double tanh(double);
API double trunc(double);
void entry(void){
 InitCommonControls();
 U n=0;
 for(U i=0;i<64;i++){
  D a={db[i]},b={db2[i]},v;F f;
  int*ep=_errno();
  *ep=0;v.d=acos(a.d);row[n++]=v.u;row[n++]=*ep;
  *ep=0;v.d=acosh(a.d);row[n++]=v.u;row[n++]=*ep;
  *ep=0;v.d=asin(a.d);row[n++]=v.u;row[n++]=*ep;
  *ep=0;v.d=asinh(a.d);row[n++]=v.u;row[n++]=*ep;
  *ep=0;v.d=atan(a.d);row[n++]=v.u;row[n++]=*ep;
  *ep=0;v.d=atan2(a.d,b.d);row[n++]=v.u;row[n++]=*ep;
  *ep=0;v.d=atanh(a.d);row[n++]=v.u;row[n++]=*ep;
  *ep=0;v.d=cos(a.d);row[n++]=v.u;row[n++]=*ep;
  *ep=0;v.d=cosh(a.d);row[n++]=v.u;row[n++]=*ep;
  *ep=0;v.d=exp(a.d);row[n++]=v.u;row[n++]=*ep;
  *ep=0;v.d=fmod(a.d,b.d);row[n++]=v.u;row[n++]=*ep;
  *ep=0;v.d=log(a.d);row[n++]=v.u;row[n++]=*ep;
  *ep=0;v.d=log2(a.d);row[n++]=v.u;row[n++]=*ep;
  *ep=0;v.d=sin(a.d);row[n++]=v.u;row[n++]=*ep;
  *ep=0;v.d=sinh(a.d);row[n++]=v.u;row[n++]=*ep;
  *ep=0;v.d=sqrt(a.d);row[n++]=v.u;row[n++]=*ep;
  *ep=0;f.f=sqrtf((float)a.d);row[n++]=f.u;row[n++]=*ep;
  *ep=0;v.d=tan(a.d);row[n++]=v.u;row[n++]=*ep;
  *ep=0;v.d=tanh(a.d);row[n++]=v.u;row[n++]=*ep;
  *ep=0;v.d=trunc(a.d);row[n++]=v.u;row[n++]=*ep;
 }
 H h=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U written=0;
 if(n!=2560||!WriteFile(h,row,sizeof row,&written,0)||written!=sizeof row||!CloseHandle(h))ExitProcess(82);
 ExitProcess(0);
}
