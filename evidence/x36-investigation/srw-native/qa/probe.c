#include "prefix.h"
API void RtlInitializeSRWLock(H*);
API void RtlAcquireSRWLockExclusive(H*);
API void RtlAcquireSRWLockShared(H*);
API B RtlTryAcquireSRWLockShared(H*);
API B RtlTryAcquireSRWLockExclusive(H*);
API void RtlReleaseSRWLockExclusive(H*);
API void RtlReleaseSRWLockShared(H*);
API void RtlInitializeConditionVariable(H*);
API void RtlWakeConditionVariable(H*);
API void RtlWakeAllConditionVariable(H*);
API U RtlSleepConditionVariableSRW(H*,H*,long long*,U);
API U SleepConditionVariableSRW(H*,H*,U,U);
API void AcquireSRWLockExclusive(H*);
API void ReleaseSRWLockShared(H*);
API B TryAcquireSRWLockExclusive(H*);
API B TryAcquireSRWLockShared(H*);
API H CreateThread(void*,H,U(*)(void*),void*,U,U*);
API U WaitForSingleObject(H,U);
API U GetTickCount(void);
API U GetExitCodeThread(H,U*);
static H lock=77,cv=91;
static U r[64];
static volatile U ready,opened;
static const B seed[128]={
#include "seed.h"
};
static U task(void*param){
 U i=(U)(H)param,*a=r+16+i*12;
 if(i<2){
   a[0]=RtlTryAcquireSRWLockExclusive(&lock);
   if(a[0])RtlReleaseSRWLockExclusive(&lock);
   a[1]=RtlTryAcquireSRWLockShared(&lock);
   if(a[1])ReleaseSRWLockShared(&lock);
   return 41+i;
 }
 AcquireSRWLockExclusive(&lock);
 ready++;
 long long wait=-80000000;
 SetLastError(707+i);
 a[0]=i==2?RtlSleepConditionVariableSRW(&cv,&lock,&wait,0):SleepConditionVariableSRW(&cv,&lock,8000,0);
 a[1]=GetLastError();
 a[2]=opened;
 a[3]=TryAcquireSRWLockShared(&lock);
 RtlReleaseSRWLockExclusive(&lock);
 return 41+i;
}
static void finish(H t,U i){
 U*a=r+16+i*12;
 a[4]=WaitForSingleObject(t,12000);a[5]=GetExitCodeThread(t,a+6);a[7]=CloseHandle(t);
}
static H start(U i){H t=CreateThread(0,0,task,(void*)(H)i,0,0);if(!t)ExitProcess(74);return t;}
void entry(void){
 InitCommonControls();RtlInitializeSRWLock(&lock);RtlInitializeConditionVariable(&cv);r[0]=lock==0&&cv==0;
 RtlAcquireSRWLockExclusive(&lock);finish(start(0),0);
 long long timeout=-500000;
 U tick=GetTickCount();SetLastError(707);
 r[1]=RtlSleepConditionVariableSRW(&cv,&lock,&timeout,0);r[2]=GetLastError();r[3]=GetTickCount()-tick;
 r[4]=TryAcquireSRWLockShared(&lock);
 r[5]=RtlSleepConditionVariableSRW(&cv,&lock,&timeout,8);r[6]=GetLastError();
 RtlReleaseSRWLockExclusive(&lock);
 RtlAcquireSRWLockShared(&lock);finish(start(1),1);timeout=0;
 SetLastError(708);
 r[7]=RtlSleepConditionVariableSRW(&cv,&lock,&timeout,1);r[8]=GetLastError();r[9]=TryAcquireSRWLockExclusive(&lock);RtlReleaseSRWLockShared(&lock);
 H a=start(2);
 for(U j=0;j<600&&!ready;j++)Sleep(5);
 RtlAcquireSRWLockExclusive(&lock);r[10]=ready;opened=seed[0]+1;RtlWakeConditionVariable(&cv);RtlReleaseSRWLockExclusive(&lock);finish(a,2);
 for(U j=0;j<4;j++)r[12+j]=r[40+j];ready=0;a=start(2);H b=start(3);
 for(U j=0;j<600&&ready<2;j++)Sleep(5);
 RtlAcquireSRWLockExclusive(&lock);r[11]=ready;opened=seed[1]+1;RtlWakeAllConditionVariable(&cv);RtlReleaseSRWLockExclusive(&lock);

 finish(a,2);finish(b,3);
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U written=0;
 if(!WriteFile(f,r,sizeof r,&written,0)||written!=sizeof r||!CloseHandle(f))ExitProcess(82);
 ExitProcess(0);
}

