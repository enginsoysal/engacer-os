#include <engine/windows/wdm1413.h>
__declspec(dllimport) wdm1413_device_object *IoGetLowerDeviceObject(wdm1413_device_object *);
__declspec(dllimport) intptr_t ObfDereferenceObject(const void *);
__declspec(dllimport) int32_t IoGetDeviceProperty(wdm1413_device_object *,uint32_t,uint32_t,void *,uint32_t *);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request){
 int32_t status=(int32_t)0xc000003eu;
 uint32_t required=0;
 void *buffer=(void *)(uintptr_t)request->system_buffer;
 wdm1413_device_object *pdo=IoGetLowerDeviceObject(device);
 if(pdo){
  if(IoGetDeviceProperty(device,1,0,0,&required)==(int32_t)0xc0000010u&&
     IoGetDeviceProperty(pdo,2,0,0,&required)==(int32_t)0xc00000f0u&&
     IoGetDeviceProperty(pdo,1,0,0,&required)==(int32_t)0xc0000023u&&required<=128){
   status=IoGetDeviceProperty(pdo,1,128,buffer,&required);
   if(!status)request->io_status.information=required;
  }
  ObfDereferenceObject(pdo);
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
