#include "prefix.h"
API H _time64(H*);
API void GetSystemTimeAsFileTime(H*);
API U GetTickCount(void);
static H r[24];
void entry(void){
 InitCommonControls();
 for(U i=0;i<3;i++){
  H *a=r+8*i;
  a[0]=GetTickCount();GetSystemTimeAsFileTime(a+1);
  a[2]=_time64(0);a[4]=(H)-1;
  a[3]=_time64(a+4);
  GetSystemTimeAsFileTime(a+5);a[6]=GetTickCount();
  if(i<2)Sleep(1400);
 }
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U n=0;
 if(!WriteFile(f,r,sizeof r,&n,0)||n!=sizeof r||!CloseHandle(f))ExitProcess(83);
 ExitProcess(0);
}
