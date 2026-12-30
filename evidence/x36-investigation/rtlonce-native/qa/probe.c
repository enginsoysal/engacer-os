#include "prefix.h"
typedef U (*cb)(H*,void*,void**);
API void RtlRunOnceInitialize(H*);
API U RtlRunOnceExecuteOnce(H*,cb,void*,void**);
API H CreateThread(void*,H,U(*)(void*),void*,U,U*);
API U WaitForSingleObject(H,U);
API U GetCurrentThreadId(void);
API U GetExitCodeThread(H,U*);
static H once[4],arg[4];
static U r[48];
static const B seed[128]={
#include "seed.h"
};
static volatile U entered,overlap;
static U invoke(H*obj,void*param,void**out){
 U i=obj-once;r[24+i]++;r[28+i]+=param==arg+i;
 if(i==0 && r[24]==1){SetLastError(949);return 0;}
 if(i==1 && !out)r[32]++;
 if(i==2){r[33]=GetCurrentThreadId();entered=1;for(U j=0;j<200&&!overlap;j++)Sleep(5);r[34]=overlap;}
 if(out)*out=arg+i;
 arg[i]=seed[i]+0x100;
 return 1;
}
static U task(void*param){
 void*v=0;r[35]=RtlRunOnceExecuteOnce(once+2,invoke,param,&v);
 r[36]=v==arg+2;
 return 53;
}
void entry(void){
 InitCommonControls();
 for(U i=0;i<4;i++){once[i]=8;RtlRunOnceInitialize(once+i);r[i]=once[i]==0;}
 void*v=0;
 r[4]=RtlRunOnceExecuteOnce(once,invoke,arg,&v);r[5]=GetLastError();
 r[6]=RtlRunOnceExecuteOnce(once,invoke,arg,&v);r[7]=v==arg;
 v=0;r[8]=RtlRunOnceExecuteOnce(once,invoke,arg+1,&v);r[9]=v==arg;
 r[10]=RtlRunOnceExecuteOnce(once+1,invoke,arg+1,0);
 r[11]=RtlRunOnceExecuteOnce(once+1,invoke,arg+1,0);
 r[12]=RtlRunOnceExecuteOnce(0,invoke,arg,&v);
 r[13]=RtlRunOnceExecuteOnce(once+3,0,arg,&v);
 r[14]=RtlRunOnceExecuteOnce((H*)((B*)once+1),invoke,arg,&v);
 RtlRunOnceInitialize(once);v=0;r[15]=RtlRunOnceExecuteOnce(once,invoke,arg,&v);r[16]=v==arg;
 U tid=0;H t=CreateThread(0,0,task,arg+2,0,&tid);
 if(!t)ExitProcess(81);
 for(U j=0;j<300&&!entered;j++)Sleep(5);
 r[17]=entered;overlap=1;
 v=0;r[18]=RtlRunOnceExecuteOnce(once+2,invoke,arg+2,&v);r[19]=v==arg+2;
 r[20]=WaitForSingleObject(t,10000);r[21]=GetExitCodeThread(t,r+22);r[23]=CloseHandle(t);
 r[37]=r[33]==tid&&tid!=GetCurrentThreadId();
 for(U i=0;i<4;i++)r[38+i]=arg[i];
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U written=0;
 if(!WriteFile(f,r,sizeof r,&written,0)||written!=sizeof r||!CloseHandle(f))ExitProcess(82);
 ExitProcess(0);
}
