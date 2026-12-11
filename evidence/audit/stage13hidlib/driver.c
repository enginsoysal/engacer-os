#include <engine/windows/wdm1413.h>
__declspec(dllimport) uint32_t TransformRequest(uint32_t);
__declspec(dllimport) uint32_t TransformOtherRequest(uint32_t);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
__declspec(dllimport) unsigned DbgPrintEx(unsigned,unsigned,const char *,...);

static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request){
    (void)device;
    uint32_t *buffer=(void *)(uintptr_t)request->system_buffer;
    uint32_t input=*buffer;
    uint32_t result=TransformRequest(input);
    unsigned bad=result!=((input<<9|input>>23)^0x4ab931ecu);
    uint32_t reversed=~input;
    bad|=TransformOtherRequest(input)!=((reversed<<9|reversed>>23)^0x4ab931ecu);
    int32_t status=bad?(int32_t)0xc000003eu:0;
    DbgPrintEx(0,0,"EXPORT_VERIFY %u\n",bad);
    if(!bad){
        *buffer=input^0x5aa5fe23u;
        request->io_status.information=4;
    }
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
