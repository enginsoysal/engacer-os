#include "prefix.h"
#include "cases.h"
int _fltused=0;
API int _dsign(double);API int _fdsign(float);
API short _dclass(double);API short _fdclass(float);
API double frexp(double,int*);API double copysign(double,double);
API double pow(double,double);API float powf(float,float);
API int *_errno(void);
typedef union { H u;double d; } D;
typedef union { U u;float f; } F;
static H row[300];
void entry(void){
 InitCommonControls();
 U n=0;
 for(U i=0;i<20;i++){
  D a={db[i]},neg={a.u^((H)1<<63)},v;
  F b={fb[i]};
  int e=737;
  row[n++]=_dsign(a.d);row[n++]=_fdsign(b.f);
  row[n++]=_dclass(a.d);row[n++]=_fdclass(b.f);
  v.d=frexp(a.d,&e);row[n++]=v.u;row[n++]=e;
  v.d=copysign(a.d,neg.d);row[n++]=v.u;
 }
 for(U i=0;i<40;i++){
  D x={powers[i][0]},y={powers[i][1]},z;
  F f;
  int*ep=_errno();*ep=0;
  z.d=pow(x.d,y.d);row[n++]=z.u;row[n++]=*ep;
  *ep=0;
  f.f=powf((float)x.d,(float)y.d);row[n++]=f.u;row[n++]=*ep;
 }
 U amt=0;H file=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,row,sizeof row,&amt,0)||amt!=sizeof row||!CloseHandle(file))ExitProcess(83);
 ExitProcess(0);
}
