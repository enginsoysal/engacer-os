#include <engine/windows/wdm1413.h>
#include <engine/windows8.h>
typedef void (*timer_callback)(void *,void *);
__declspec(dllimport) void *ExAllocateTimer(timer_callback,void *,unsigned);
__declspec(dllimport) uint8_t ExSetTimer(void *,int64_t,int64_t,const int64_t *);
__declspec(dllimport) uint8_t ExDeleteTimer(void *,uint8_t,uint8_t,const void *);
__declspec(dllimport) uint8_t KeGetCurrentIrql(void);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
__declspec(dllimport) unsigned DbgPrintEx(unsigned,unsigned,const char *,...);

static uint64_t event;
static void *alarm;
static unsigned callbacks;

static uint64_t call(unsigned operation,uintptr_t a,uintptr_t b) {
    register uintptr_t fourth __asm__("r10")=0;
    register uintptr_t fifth __asm__("r8")=0;
    uint64_t result=operation;
    __asm__ volatile("int $0x80":"+a"(result):"D"(a),"S"(b),"d"(0),"r"(fourth),"r"(fifth):"memory","rcx","r11");
    return result;
}

static void expired(void *timer,void *context) {
    if(timer!=alarm||context!=&event||KeGetCurrentIrql()!=2)callbacks=100;
    else ++callbacks;
    DbgPrintEx(0,0,"EXEC_TIMER_CALLBACK\n");
    call(W8_SYS_SYNC_OPERATION,event,1);
}

static unsigned verify(void) {
    w8_sync_request142 create={.kind=1,.maximum=1};
    w8_sync_result142 result={0};
    if(call(W8_SYS_SYNC_CREATE,(uintptr_t)&create,(uintptr_t)&result))return 1;
    event=result.handle;
    alarm=ExAllocateTimer(expired,&event,8);
    if(!alarm)return 2;
    const int64_t parameters[]={0,-1};
    if(ExSetTimer(alarm,-800000,0,parameters))return 3;
    DbgPrintEx(0,0,"EXEC_TIMER_ARMED\n");
    w8_wait_request142 wait={.handles={event},.count=1,.timeout=UINT32_MAX};
    if(call(W8_SYS_WAIT_OBJECTS,(uintptr_t)&wait,0)||callbacks!=1)return 4;
    if(ExDeleteTimer(alarm,1,1,0))return 5;
    if(call(W8_SYS_SYNC_CLOSE,event,0))return 6;
    return 0;
}

static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request) {
    (void)device;
    unsigned result=verify();
    DbgPrintEx(0,0,"EXEC_TIMER_VERIFY %u\n",result);
    if(!result){
        *(uint32_t *)(uintptr_t)request->system_buffer^=0x5aa5fe23u;
        request->io_status.information=4;
    }
    int32_t status=result?(int32_t)0xc000003eu:0;
    request->io_status.result.status=status;
    IofCompleteRequest(request,0);
    return status;
}
int32_t DriverEntry(wdm1413_driver_object *driver,const void *path) {
    (void)path;
    driver->major_function[14]=(uintptr_t)dispatch;
    return 0;
}
void *volatile relocation_anchor=(void *)DriverEntry;

void *memset(void *destination,int value,size_t count) {
    volatile uint8_t *bytes=destination;
    for(size_t i=0;i<count;i++)bytes[i]=(uint8_t)value;
    return destination;
}
