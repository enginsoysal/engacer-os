#include <engine/windows/wdm1413.h>

__declspec(dllimport) void *ExAllocatePool2(uint64_t,uint64_t,uint32_t);
__declspec(dllimport) void ExFreePool(void *);
__declspec(dllimport) uint32_t IoWMIDeviceObjectToProviderId(const wdm1413_device_object *);
__declspec(dllimport) int32_t IoWMIWriteEvent(const void *);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
__declspec(dllimport) unsigned DbgPrintEx(unsigned,unsigned,const char *,...);

static unsigned verify(wdm1413_device_object *device){
    uint32_t provider=IoWMIDeviceObjectToProviderId(device);
    if(!provider||IoWMIDeviceObjectToProviderId(device)!=provider
        ||IoWMIDeviceObjectToProviderId(0)||IoWMIDeviceObjectToProviderId((const void *)&provider))return 1;
    uint32_t *event=ExAllocatePool2(0x40,64,0x33494d57u);
    if(!event)return 2;
    event[0]=64;
    event[1]=provider;
    event[11]=8;
    event[15]=0x112bc51du;
    int32_t sent=IoWMIWriteEvent(event);
    unsigned retained=event[15]==0x112bc51du;
    ExFreePool(event);
    uint32_t *second=ExAllocatePool2(0x40,64,0x34494d57u);
    if(!second)return 3;
    unsigned cleared=second==event&&!second[15];
    ExFreePool(second);
    return sent!=(int32_t)0xc0000001u||!retained||!cleared?4:0;
}
static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request){

    unsigned result=verify(device);
    DbgPrintEx(0,0,"WMI_EVENT_VERIFY %u\n",result);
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
