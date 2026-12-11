#include <engine/windows/wdm1413.h>

__declspec(dllimport) uint8_t ExTryAcquirePushLockExclusiveEx(uint64_t *,unsigned);
__declspec(dllimport) void ExAcquirePushLockExclusiveEx(uint64_t *,unsigned);
__declspec(dllimport) void ExReleasePushLockExclusiveEx(uint64_t *,unsigned);
__declspec(dllimport) void ExAcquirePushLockSharedEx(uint64_t *,unsigned);
__declspec(dllimport) void ExReleasePushLockSharedEx(uint64_t *,unsigned);
__declspec(dllimport) void KeEnterCriticalRegion(void);
__declspec(dllimport) void KeLeaveCriticalRegion(void);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
__declspec(dllimport) unsigned DbgPrintEx(unsigned,unsigned,const char *,...);

static uint64_t locks[2]={0,0x231d85e7d18e7401ull};

static unsigned verify(void){
    KeEnterCriticalRegion();
    if(!ExTryAcquirePushLockExclusiveEx(locks,0)||locks[0]!=1)return 1;
    if(ExTryAcquirePushLockExclusiveEx(locks,0)||locks[0]!=1)return 2;
    ExReleasePushLockExclusiveEx(locks,0);
    if(locks[0])return 3;
    ExAcquirePushLockSharedEx(locks,0);
    if(locks[0]!=17||ExTryAcquirePushLockExclusiveEx(locks,0))return 4;
    ExAcquirePushLockSharedEx(locks,0);
    if(locks[0]!=33)return 5;
    ExReleasePushLockSharedEx(locks,0);
    if(locks[0]!=17||ExTryAcquirePushLockExclusiveEx(locks,0))return 6;
    ExReleasePushLockSharedEx(locks,0);
    if(locks[0])return 7;
    ExAcquirePushLockExclusiveEx(locks,0);
    if(locks[0]!=1)return 8;
    ExReleasePushLockExclusiveEx(locks,0);
    KeLeaveCriticalRegion();
    return locks[0]||locks[1]!=0x231d85e7d18e7401ull?9:0;
}
static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request){
    (void)device;
    unsigned result=verify();
    DbgPrintEx(0,0,"PUSH_LOCK_VERIFY %u\n",result);
    if(!result){
        *(uint32_t *)(uintptr_t)request->system_buffer^=0x5aa5fe23u;
        request->io_status.information=4;
    }
    int32_t status=result?(int32_t)0xc000003eu:0;
    request->io_status.result.status=status;
    IofCompleteRequest(request,0);
    return status;
}

int32_t DriverEntry(wdm1413_driver_object *driver,const void *path){
    (void)path;
    driver->major_function[14]=(uintptr_t)dispatch;
    return 0;
}
void *volatile relocation_anchor=(void *)DriverEntry;
