#include "prefix.h"
#include "cases.h"
int _fltused=0;
API double strtod(const char*,char**);API double wcstod(const W*,W**);
API float strtof(const char*,char**);API float wcstof(const W*,W**);
API int *_errno(void);
typedef union { H u;double d; } D;
typedef union { U u;float f; } F;
static H row[1200];static W wide[2048];
void entry(void){
 InitCommonControls();U n=0;
 for(U i=0;i<100;i++){
  D d;F f;char*a=0;W*b=0;
  const char*x=cases[i];U j=0;
  do{wide[j]=(B)x[j];}while(x[j++]);
  int*ep=_errno();*ep=0;
  d.d=strtod(x,&a);row[n++]=d.u;row[n++]=a-x;row[n++]=*ep;
  *ep=0;a=0;f.f=strtof(x,&a);row[n++]=f.u;row[n++]=a-x;row[n++]=*ep;
  *ep=0;d.d=wcstod(wide,&b);row[n++]=d.u;row[n++]=b-wide;row[n++]=*ep;
  *ep=0;b=0;f.f=wcstof(wide,&b);row[n++]=f.u;row[n++]=b-wide;row[n++]=*ep;
 }
 U amt=0;H file=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,row,sizeof row,&amt,0)||amt!=sizeof row||!CloseHandle(file))ExitProcess(83);
 ExitProcess(0);
}
