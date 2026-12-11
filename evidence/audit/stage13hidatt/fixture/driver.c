#include <engine/windows/wdm1413.h>
__declspec(dllimport) int32_t IoCreateDevice(wdm1413_driver_object *,uint32_t,const void *,uint32_t,uint32_t,uint8_t,wdm1413_device_object **);
__declspec(dllimport) void IoDeleteDevice(wdm1413_device_object *);
__declspec(dllimport) wdm1413_device_object *IoGetLowerDeviceObject(wdm1413_device_object *);
__declspec(dllimport) wdm1413_device_object *IoGetAttachedDeviceReference(wdm1413_device_object *);
__declspec(dllimport) wdm1413_device_object *IoAttachDeviceToDeviceStack(wdm1413_device_object *,wdm1413_device_object *);
__declspec(dllimport) void IoDetachDevice(wdm1413_device_object *);
__declspec(dllimport) intptr_t ObfDereferenceObject(const void *);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
static unsigned verify(wdm1413_device_object *device){
 wdm1413_device_object *pdo=IoGetLowerDeviceObject(device);
 wdm1413_driver_object *driver=(void *)(uintptr_t)device->driver_object;
 wdm1413_device_object *one=0,*two=0;
 if(!pdo)return 0;
 int32_t first=IoCreateDevice(driver,8,0,0x22,0,0,&one);
 int32_t second=IoCreateDevice(driver,8,0,0x22,0,0,&two);
 unsigned valid=0;
 if(!first&&!second){
  static wdm1413_device_object foreign;
  valid=IoAttachDeviceToDeviceStack(one,&foreign)==0&&IoAttachDeviceToDeviceStack(one,one)==0;
  wdm1413_device_object *lower=IoAttachDeviceToDeviceStack(one,pdo);
  if(lower){
   valid&=lower==device&&one->stack_size==3&&device->attached_device==(uintptr_t)one;
   wdm1413_device_object *upper_lower=IoAttachDeviceToDeviceStack(two,pdo);
   if(upper_lower){
    valid&=upper_lower==one&&two->stack_size==4&&one->attached_device==(uintptr_t)two;
    wdm1413_device_object *top=IoGetAttachedDeviceReference(pdo);
    wdm1413_device_object *previous=IoGetLowerDeviceObject(two);
    valid&=top==two&&previous==one&&IoAttachDeviceToDeviceStack(one,two)==0;
    ObfDereferenceObject(top);
    if(previous)ObfDereferenceObject(previous);
    IoDetachDevice(upper_lower);
    top=IoGetAttachedDeviceReference(pdo);
    valid&=top==one&&two->stack_size==1&&!one->attached_device&&!IoGetLowerDeviceObject(two);
    ObfDereferenceObject(top);
   }else valid=0;
   IoDetachDevice(lower);
   wdm1413_device_object *top=IoGetAttachedDeviceReference(pdo);
   valid&=top==device&&one->stack_size==1&&!device->attached_device&&!IoGetLowerDeviceObject(one);
   ObfDereferenceObject(top);
  }else valid=0;
 }
 if(two)IoDeleteDevice(two);
 if(one)IoDeleteDevice(one);
 ObfDereferenceObject(pdo);
 return valid;
}
static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request){

 int32_t status=verify(device)?0:(int32_t)0xc000003eu;
 if(!status){
  *(uint32_t *)(uintptr_t)request->system_buffer^=0x5aa5fe23u;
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
