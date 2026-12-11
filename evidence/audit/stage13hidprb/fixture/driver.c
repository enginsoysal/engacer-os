#include <engine/windows/wdm1413.h>
__declspec(dllimport) void ProbeForWrite(void*,size_t,unsigned);
__declspec(dllimport) void ProbeForRead(const void*,size_t,unsigned);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp*,uint8_t);
unsigned long _exception_code(void);
static __declspec(noinline) int32_t check_buffers(uint32_t *buffer){
 ProbeForRead(buffer,4,4);
 ProbeForWrite(buffer,4,4);
 ProbeForWrite((void*)1,0,4);
 __try {
  ProbeForWrite((void*)0x1000,4,4);
  return (int32_t)0xc000003eu;
 } __except(_exception_code()==0xc0000005u) {}
 __try {
  ProbeForRead((uint8_t*)buffer+1,2,4);
  return (int32_t)0xc000003eu;
 } __except(_exception_code()==0x80000002u) {}
 *buffer^=0x5aa5fe23u;
 return 0;
}
static int32_t control(wdm1413_device_object *device,wdm1413_irp *request){
 (void)device;
 int32_t status=check_buffers((void*)(uintptr_t)request->system_buffer);
 if(!status)request->io_status.information=4;
 request->io_status.result.status=status;
 IofCompleteRequest(request,0);
 return status;
}
int32_t DriverEntry(wdm1413_driver_object *driver,const void *path){
 (void)path;
 driver->major_function[14]=(uintptr_t)control;
 return 0;
}
