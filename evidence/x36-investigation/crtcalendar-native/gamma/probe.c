#include "prefix.h"
#include "cases.h"
int _fltused=0;
API double lgamma(double);API float lgammaf(float);
API long double lgammal(long double);
API int *_errno(void);
typedef union { H u;double d; } D;
typedef union { U u;float f; } F;
_Static_assert(sizeof(long double)==8,"Windows ABI");
static H row[576];
void entry(void){
 InitCommonControls();
 U n=0;
 for(U i=0;i<96;i++){
  D a={db[i]},v;F f;
  int*ep=_errno();*ep=0;
  v.d=lgamma(a.d);row[n++]=v.u;row[n++]=*ep;
  *ep=0;f.f=lgammaf((float)a.d);row[n++]=f.u;row[n++]=*ep;
  *ep=0;v.d=lgammal(a.d);row[n++]=v.u;row[n++]=*ep;
 }
 U amt=0;H file=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,row,sizeof row,&amt,0)||amt!=sizeof row||!CloseHandle(file))ExitProcess(83);
 ExitProcess(0);
}
