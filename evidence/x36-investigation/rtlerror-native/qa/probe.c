#include "prefix.h"
API U RtlGetLastWin32Error(void);
API void RtlSetLastWin32Error(U);
API U RtlQueryPerformanceCounter(H*);
API U RtlQueryPerformanceFrequency(H*);
API U QueryPerformanceFrequency(H*);
API U QueryPerformanceCounter(H*);
API H CreateThread(void*,H,U(*)(void*),void*,U,U*);
API U WaitForSingleObject(H,U);
API U GetTickCount(void);
API U GetExitCodeThread(H,U*);
static H r[48];
static volatile U phase;
static const B seed[128]={
#include "seed.h"
};
static U waitfor(U n){for(U j=0;j<800&&phase!=n;j++)Sleep(5);return phase==n;}
static U task(void*param){
 r[16]=waitfor(1);
 RtlSetLastWin32Error(0x81000000+seed[1]);r[17]=GetLastError();r[18]=RtlGetLastWin32Error();
 r[19]=RtlQueryPerformanceFrequency(r+20);r[21]=RtlQueryPerformanceCounter(r+22);
 phase=2;r[23]=waitfor(3);r[24]=GetLastError();r[25]=RtlGetLastWin32Error();
 SetLastError(0x16000000+seed[2]);r[26]=RtlGetLastWin32Error();r[27]=GetLastError();
 phase=4;return 63;
}
void entry(void){
 InitCommonControls();U tid=0,rc=0;H t=CreateThread(0,0,task,0,0,&tid);
 if(!t)ExitProcess(74);
 SetLastError(seed[0]+300);r[0]=RtlGetLastWin32Error();
 r[1]=RtlQueryPerformanceFrequency(r+2);r[3]=QueryPerformanceFrequency(r+4);
 r[5]=QueryPerformanceCounter(r+6);r[7]=RtlQueryPerformanceCounter(r+8);
 phase=1;r[9]=waitfor(2);r[10]=GetLastError();r[11]=RtlGetLastWin32Error();
 RtlSetLastWin32Error(0xf2000000+seed[3]);
 phase=3;r[12]=waitfor(4);r[13]=GetLastError();r[14]=RtlGetLastWin32Error();
 r[28]=WaitForSingleObject(t,10000);r[29]=GetExitCodeThread(t,&rc);r[30]=rc;r[31]=CloseHandle(t);
 U tick=GetTickCount();r[32]=RtlQueryPerformanceCounter(r+33);Sleep(152);
 r[34]=RtlQueryPerformanceCounter(r+35);r[36]=QueryPerformanceCounter(r+37);r[38]=GetTickCount()-tick;
 r[39]=RtlQueryPerformanceCounter(0);r[40]=GetLastError();r[41]=RtlGetLastWin32Error();
 r[42]=RtlQueryPerformanceFrequency(0);r[43]=GetLastError();r[44]=RtlGetLastWin32Error();
 RtlSetLastWin32Error(0);r[45]=GetLastError();
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U written=0;
 if(!WriteFile(f,r,sizeof r,&written,0)||written!=sizeof r||!CloseHandle(f))ExitProcess(82);
 ExitProcess(0);
}
