#include "prefix.h"
API U OpenProcessToken(H,U,H*);
static U r[16];
void entry(void){InitCommonControls(); H h=0;
r[0]=OpenProcessToken((H)-1,8,&h);r[1]=h!=0;
r[2]=CloseHandle(h);
r[3]=CloseHandle(h);r[4]=GetLastError();
h=123;r[5]=OpenProcessToken(0,8,&h);r[6]=GetLastError();r[7]=h==0;
r[8]=OpenProcessToken((H)-1,8,0);r[9]=GetLastError();
r[10]=OpenProcessToken((H)-1,8,&h);r[11]=CloseHandle(h);
H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U written=0;
if(!WriteFile(f,r,sizeof r,&written,0)||written!=sizeof r||!CloseHandle(f))ExitProcess(82);
ExitProcess(0);
}
