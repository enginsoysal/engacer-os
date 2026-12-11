#include <engine/windows/wdm1413.h>
__declspec(dllimport) __declspec(noreturn) void KeBugCheckEx(uint32_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t);
static int32_t control(wdm1413_device_object *device,wdm1413_irp *request){
 (void)device;(void)request;
 KeBugCheckEx(0x418c,1,2,3,4);
}
int32_t DriverEntry(wdm1413_driver_object *driver,const void *path){
 (void)path;
 driver->major_function[14]=(uintptr_t)control;
 return 0;
}
