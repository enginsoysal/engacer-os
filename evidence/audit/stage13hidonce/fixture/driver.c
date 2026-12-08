#include <engine/windows/wdm1413.h>

typedef int (*initializer)(uint64_t *,void *,void **);
__declspec(dllimport) int32_t RtlRunOnceExecuteOnce(uint64_t *,initializer,void *,void **);
__declspec(dllimport) int32_t ZwPowerInformation(unsigned,const void *,unsigned,void *,unsigned);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
__declspec(dllimport) unsigned DbgPrintEx(unsigned,unsigned,const char *,...);

static uint64_t once,context;
static unsigned calls;
static int initialize(uint64_t *state,void *arg,void **result){
    ++calls;
    if(state!=&once||arg!=&context)return 0;
    *result=arg;
    return 1;
}

static unsigned verify(void){
    void *first=0,*second=0;
    if(RtlRunOnceExecuteOnce(&once,initialize,&context,&first)||first!=&context)return 1;
    if(RtlRunOnceExecuteOnce(&once,initialize,0,&second)||second!=first||calls!=1)return 2;
    uint64_t input=63,output=0x5C2B8D426329A15Eull;
    if(ZwPowerInformation(87,&input,8,&output,8)!=(int32_t)0xc00000bbu||
       output!=0x5C2B8D426329A15Eull)return 3;
    return 0;
}

static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request){
    (void)device;
    unsigned result=verify();
    DbgPrintEx(0,0,"RUN_ONCE_VERIFY %u\n",result);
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
