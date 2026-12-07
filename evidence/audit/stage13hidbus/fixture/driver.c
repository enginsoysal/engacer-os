#include <engine/windows/wdm1413.h>
__declspec(dllimport) int32_t IoCreateDevice(wdm1413_driver_object*,uint32_t,const void*,uint32_t,uint32_t,uint8_t,wdm1413_device_object**);
__declspec(dllimport) void IoDeleteDevice(wdm1413_device_object*);
__declspec(dllimport) void IoInvalidateDeviceRelations(wdm1413_device_object*,unsigned);
__declspec(dllimport) wdm1413_device_object *IoGetLowerDeviceObject(wdm1413_device_object*);
__declspec(dllimport) void ObfDereferenceObject(void*);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp*,uint8_t);
__declspec(dllimport) void *ExAllocatePool2(uint64_t,size_t,uint32_t);
__declspec(dllimport) unsigned DbgPrintEx(unsigned,unsigned,const char*,...);
static wdm1413_device_object *child;
static unsigned query_count;
static int32_t finish(wdm1413_irp *request,int32_t status,uint64_t info){
 request->io_status.result.status=status;
 request->io_status.information=info;
 IofCompleteRequest(request,0);
 return status;
}
static int32_t control(wdm1413_device_object *device,wdm1413_irp *request){
 wdm1413_driver_object *driver=(void*)(uintptr_t)device->driver_object;
 int32_t status=IoCreateDevice(driver,0,0,0x22,0,0,&child);
 if(status<0)return finish(request,status,0);
 wdm1413_device_object *lower=IoGetLowerDeviceObject(device);
 if(!lower)return finish(request,(int32_t)0xc000000du,0);
 IoInvalidateDeviceRelations(lower,0);
 ObfDereferenceObject(lower);
 return finish(request,0,0);
}
static int32_t pnp(wdm1413_device_object *device,wdm1413_irp *request){
 const wdm1413_io_stack *stack=(void*)(uintptr_t)request->current_stack;
 if(!child||query_count||stack->major_function!=27||stack->minor_function!=7||
    stack->parameters.reserved_parameters[0]||stack->device_object!=(uintptr_t)device)
  return finish(request,(int32_t)0xc000000du,0);
 struct relation {uint32_t count,padding;uintptr_t child;};
 struct relation *relations=ExAllocatePool2(0x40,sizeof(*relations),0x52627573);
 if(!relations)return finish(request,(int32_t)0xc000009au,0);
 relations->count=1;
 relations->padding=0;
 relations->child=(uintptr_t)child;
 ++query_count;
 DbgPrintEx(0,0,"WDM_BUS_RELATIONS_CALLBACK\n");
 return finish(request,0,(uintptr_t)relations);
}
static void unload(wdm1413_driver_object *driver){
 (void)driver;
 if(child)IoDeleteDevice(child);
 if(query_count==1)DbgPrintEx(0,0,"WDM_BUS_UNLOAD_AFTER_RELATIONS\n");
}
int32_t DriverEntry(wdm1413_driver_object *driver,const void *path){
 (void)path;
 driver->major_function[14]=(uintptr_t)control;
 driver->major_function[27]=(uintptr_t)pnp;
 driver->driver_unload=(uintptr_t)unload;
 return 0;
}
