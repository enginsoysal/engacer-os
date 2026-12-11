#include <engine/windows/wdm1413.h>

__declspec(dllimport) uint8_t ExAcquireSpinLockExclusive(uint32_t *);
__declspec(dllimport) void ExReleaseSpinLockExclusive(uint32_t *,uint8_t);
__declspec(dllimport) uint8_t ExAcquireSpinLockShared(uint32_t *);
__declspec(dllimport) void ExReleaseSpinLockShared(uint32_t *,uint8_t);
__declspec(dllimport) void ExAcquireSpinLockSharedAtDpcLevel(uint32_t *);
__declspec(dllimport) void ExReleaseSpinLockSharedFromDpcLevel(uint32_t *);
__declspec(dllimport) uint8_t KeGetCurrentIrql(void);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
__declspec(dllimport) unsigned DbgPrintEx(unsigned,unsigned,const char *,...);

static uint32_t locks[4]={0,0x231d85e7u,0,0xd18e7401u};

static unsigned verify(void){
    if(KeGetCurrentIrql())return 1;
    unsigned outer=ExAcquireSpinLockExclusive(&locks[0]);
    unsigned exclusive=KeGetCurrentIrql()==2&&locks[0]&&locks[1]==0x231d85e7u;
    ExAcquireSpinLockSharedAtDpcLevel(&locks[2]);
    unsigned shared=KeGetCurrentIrql()==2&&locks[2]&&locks[2]!=locks[0]&&locks[3]==0xd18e7401u;
    ExReleaseSpinLockSharedFromDpcLevel(&locks[2]);
    unsigned nested=KeGetCurrentIrql()==2&&!locks[2]&&locks[0];
    ExReleaseSpinLockExclusive(&locks[0],(uint8_t)outer);
    if(outer||!exclusive||!shared||!nested||KeGetCurrentIrql()||locks[0])return 2;
    unsigned previous=ExAcquireSpinLockShared(&locks[0]);
    shared=KeGetCurrentIrql()==2&&locks[0]!=0;
    ExReleaseSpinLockShared(&locks[0],(uint8_t)previous);
    if(previous||!shared||KeGetCurrentIrql()||locks[0]||locks[1]!=0x231d85e7u||locks[3]!=0xd18e7401u)return 3;
    return 0;
}

static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request){
    (void)device;
    unsigned result=verify();
    DbgPrintEx(0,0,"EXEC_LOCK_VERIFY %u\n",result);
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
