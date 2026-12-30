#include "prefix.h"
#include "cases.h"
int _fltused=0;
API int *_errno(void);
typedef union { H u;double d;float f; } V;
static H row[6560];
void entry(void){
 InitCommonControls();
 U n=0;
 int*ep=_errno();
 for(U i=0;i<80;i++){
   V value,out;
   double a=((V){cases[i].a}).d,b=((V){cases[i].b}).d,c=((V){cases[i].c}).d;
   RUN_CASES();
 }
 H h=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U written=0;
 if(n!=6560||!WriteFile(h,row,sizeof row,&written,0)||written!=sizeof row||!CloseHandle(h))ExitProcess(82);
 ExitProcess(0);
}
