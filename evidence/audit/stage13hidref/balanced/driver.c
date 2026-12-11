#include <engine/windows/wdm1413.h>
__declspec(dllimport) int32_t IoCreateDevice(wdm1413_driver_object*,uint32_t,const void*,uint32_t,uint32_t,uint8_t,wdm1413_device_object**);
__declspec(dllimport) void IoDeleteDevice(wdm1413_device_object*);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp*,uint8_t);
__declspec(dllimport) intptr_t ObfReferenceObject(const void*);
__declspec(dllimport) intptr_t ObfDereferenceObject(const void*);
static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request){
 wdm1413_driver_object *driver=(void*)(uintptr_t)device->driver_object;
 wdm1413_device_object *first=0,*second=0;
 int32_t status=IoCreateDevice(driver,32,0,0x22,0x100,1,&first);
 if(status<0)goto complete;
 status=IoCreateDevice(driver,16,0,0x22,0,0,&second);
 if(status<0){IoDeleteDevice(first);goto complete;}
 uint8_t *extension=(void*)(uintptr_t)first->device_extension;
 if(!extension||first->type!=3||first->size!=sizeof(*first)||first->driver_object!=(uintptr_t)driver||
    first->flags!=0x88||first->characteristics!=0x100||first->stack_size!=1||
    driver->device_object!=(uintptr_t)second||second->next_device!=(uintptr_t)first||
    first->next_device!=(uintptr_t)device)status=(int32_t)0xc000003eu;
 if(extension)for(unsigned i=0;i<32;i++){
  if(extension[i])status=(int32_t)0xc000003eu;
  extension[i]=(uint8_t)(i^23);
 }
 ObfReferenceObject(device);
 ObfReferenceObject(first);
 ObfReferenceObject(first);
 ObfDereferenceObject(first);
 ObfDereferenceObject(device);
 ObfDereferenceObject(first);
 IoDeleteDevice(first);
 if(second->next_device!=(uintptr_t)device)status=(int32_t)0xc000003eu;
 IoDeleteDevice(second);
 if(driver->device_object!=(uintptr_t)device)status=(int32_t)0xc000003eu;
 wdm1413_device_object *invalid=0;
 if(IoCreateDevice(driver,UINT32_MAX,0,0x22,0,0,&invalid)!=(int32_t)0xc000000du||invalid)
  status=(int32_t)0xc000003eu;
 if(!status){
  uint32_t *value=(void*)(uintptr_t)request->system_buffer;
  *value^=0x5aa5fe23u;
  request->io_status.information=4;
 }
 complete:
 request->io_status.result.status=status;
 IofCompleteRequest(request,0);
 return status;
}
int32_t DriverEntry(wdm1413_driver_object *driver,const void *path){
 (void)path;
 driver->major_function[14]=(uintptr_t)dispatch;
 return 0;
}
