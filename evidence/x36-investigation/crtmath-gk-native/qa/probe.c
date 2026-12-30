#include "prefix.h"
#include "cases.h"
int _fltused=0;
API int *_errno(void);
typedef union { H u;double d; } D;
typedef union { U u;float f; } F;
static H row[1984];
API double exp2(double);API float expf(float);API float floorf(float);
API double log1p(double);API float log1pf(float);API float logf(float);
API long lrint(double);API double round(double);API float roundf(float);
API int rand(void);API void srand(U);
#define CALLD(foo) *ep=0;v.d=foo(a.d);row[n++]=v.u;row[n++]=*ep
#define CALLF(foo) *ep=0;f.f=foo((float)a.d);row[n++]=f.u;row[n++]=*ep
void entry(void){
 InitCommonControls();
 U n=0;
 for(U i=0;i<96;i++){
  D a={db[i]},v;F f;
  int*ep=_errno();
  CALLD(exp2);CALLF(expf);CALLF(floorf);CALLD(log1p);CALLF(log1pf);CALLF(logf);
  *ep=0;row[n++]=(U)lrint(a.d);row[n++]=*ep;
  CALLD(round);CALLF(roundf);
 }
 for(U i=0;i<8;i++){
   srand(seeds[i]);
   for(U j=0;j<24;j++)row[n++]=rand();
   srand(seeds[i]);
   for(U j=0;j<8;j++)row[n++]=rand();
 }
 H h=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U written=0;
 if(n!=1984||!WriteFile(h,row,sizeof row,&written,0)||written!=sizeof row||!CloseHandle(h))ExitProcess(82);
 ExitProcess(0);
}
