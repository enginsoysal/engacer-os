#include <engine/windows/wdm1413.h>

typedef struct {uintptr_t next,previous;void (*callback)(void *);void *context;} work_item;
__declspec(dllimport) void ExQueueWorkItem(work_item *,unsigned);
__declspec(dllimport) void ExAcquirePushLockExclusiveEx(uint64_t *,unsigned);
__declspec(dllimport) void ExReleasePushLockExclusiveEx(uint64_t *,unsigned);
__declspec(dllimport) void ExAcquirePushLockSharedEx(uint64_t *,unsigned);
__declspec(dllimport) void ExReleasePushLockSharedEx(uint64_t *,unsigned);
__declspec(dllimport) void KeEnterCriticalRegion(void);
__declspec(dllimport) void KeLeaveCriticalRegion(void);
__declspec(dllimport) void KeInitializeEvent(void *,unsigned,uint8_t);
__declspec(dllimport) int32_t KeSetEvent(void *,int32_t,uint8_t);
__declspec(dllimport) int32_t KeWaitForSingleObject(void *,unsigned,int8_t,uint8_t,const int64_t *);
__declspec(dllimport) void KeInitializeSpinLock(uint64_t *);
__declspec(dllimport) uint8_t KeAcquireSpinLockRaiseToDpc(uint64_t *);
__declspec(dllimport) void KeReleaseSpinLock(uint64_t *,uint8_t);
__declspec(dllimport) uint8_t KeGetCurrentIrql(void);
__declspec(dllimport) uintptr_t PsGetCurrentThreadId(void);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
__declspec(dllimport) unsigned DbgPrintEx(unsigned,unsigned,const char *,...);

static uint64_t lock,spin,started[3],finished[3];
static uintptr_t owner;
static unsigned observed;
static work_item item;
static const unsigned context_value=0x9ca7312du;

static void work(void *context){
    unsigned valid=PsGetCurrentThreadId()!=owner&&!KeGetCurrentIrql()
        &&context==&context_value&&!item.next&&!item.previous;
    KeEnterCriticalRegion();
    KeSetEvent(started,0,0);
    ExAcquirePushLockSharedEx(&lock,0);
    observed=valid&&lock==17?context_value:1;
    ExReleasePushLockSharedEx(&lock,0);
    KeLeaveCriticalRegion();
    KeSetEvent(finished,0,0);
}

static unsigned verify(void){
    const int64_t short_wait=-100000,long_wait=-5000000;
    KeInitializeEvent(started,0,0);
    KeInitializeEvent(finished,0,0);
    KeInitializeSpinLock(&spin);
    item=(work_item){.callback=work,.context=(void *)&context_value};
    owner=PsGetCurrentThreadId();
    KeEnterCriticalRegion();
    ExAcquirePushLockExclusiveEx(&lock,0);
    uint8_t level=KeAcquireSpinLockRaiseToDpc(&spin);
    ExQueueWorkItem(&item,1);
    KeReleaseSpinLock(&spin,level);
    unsigned started_ok=KeWaitForSingleObject(started,0,0,0,&long_wait)==0;
    unsigned remained_blocked=KeWaitForSingleObject(finished,0,0,0,&short_wait)==258;
    ExReleasePushLockExclusiveEx(&lock,0);
    KeLeaveCriticalRegion();
    unsigned finished_ok=KeWaitForSingleObject(finished,0,0,0,&long_wait)==0;
    if(!started_ok||!remained_blocked||!finished_ok)return 1;
    return observed!=context_value||lock||KeGetCurrentIrql()?2:0;
}
static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request){
    (void)device;
    unsigned result=verify();
    DbgPrintEx(0,0,"EXEC_WORK_VERIFY %u\n",result);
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
