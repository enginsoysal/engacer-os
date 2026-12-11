#include <engine/windows/wdm1413.h>

__declspec(dllimport) int32_t IoOpenDeviceRegistryKey(wdm1413_device_object *,unsigned,unsigned,uint64_t *);
__declspec(dllimport) wdm1413_device_object *IoGetLowerDeviceObject(wdm1413_device_object *);
__declspec(dllimport) void ObfDereferenceObject(const void *);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
__declspec(dllimport) int32_t ZwQueryValueKey(uint64_t,const wdm1413_unicode_string *,unsigned,void *,unsigned,unsigned *);
__declspec(dllimport) int32_t ZwSetValueKey(uint64_t,const wdm1413_unicode_string *,unsigned,unsigned,const void *,unsigned);
__declspec(dllimport) int32_t ZwClose(uint64_t);

static unsigned verify(wdm1413_device_object *device,uint32_t input) {
    static const uint16_t name[]=L"DeviceRegistryProbe";
    wdm1413_unicode_string value={sizeof(name)-2,sizeof(name),0,(uintptr_t)name};
    uint64_t handle=1;
    if(IoOpenDeviceRegistryKey(device,1,1,&handle)!=(int32_t)0xc000009du||handle)return 1;
    wdm1413_device_object *pdo=IoGetLowerDeviceObject(device);
    if(!pdo)return 2;
    int32_t status=IoOpenDeviceRegistryKey(pdo,1,input?3:0x1f0000u,&handle);
    ObfDereferenceObject(pdo);
    if(status||!handle)return 3;
    unsigned required=0;
    uint32_t data[4]={0};
    unsigned result=0;
    if(input){
        if(ZwSetValueKey(handle,&value,0,4,&input,sizeof(input)))result=4;
    }else{
        uint32_t replacement=0x2847cbacu;
        if(ZwSetValueKey(handle,&value,0,4,&replacement,4)!=(int32_t)0xc0000022u)result=5;
        if(ZwQueryValueKey(handle,&value,2,data,sizeof(data),&required)||
           required!=16||data[1]!=4||data[2]!=4||data[3]!=0x6e742203u)result=6;
    }
    if(ZwClose(handle)||ZwQueryValueKey(handle,&value,2,data,sizeof(data),&required)!=(int32_t)0xc0000008u)result=7;
    return result;
}

static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request) {
    unsigned result=verify(device,*(uint32_t *)(uintptr_t)request->system_buffer);
    int32_t status=result?(int32_t)(0xc000003eu+result):0;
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
