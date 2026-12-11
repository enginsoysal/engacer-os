#include <engine/windows/wdm1413.h>
__declspec(dllimport) void KeInitializeEvent(void*,unsigned,uint8_t);
__declspec(dllimport) int32_t KeSetEvent(void*,int32_t,uint8_t);
__declspec(dllimport) void KeClearEvent(void*);
__declspec(dllimport) int32_t KeResetEvent(void*);
__declspec(dllimport) int32_t KeWaitForSingleObject(void*,unsigned,int8_t,uint8_t,const int64_t*);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp*,uint8_t);
static uint64_t event[3];
static int32_t control(wdm1413_device_object *device,wdm1413_irp *request){
 (void)device;
 const int64_t now=0;
 KeInitializeEvent(event,0,1);
 int ok=KeWaitForSingleObject(event,0,0,0,&now)==0;
 KeClearEvent(event);
 ok&=KeWaitForSingleObject(event,0,0,0,&now)==258;
 ok&=KeSetEvent(event,0,0)==0;
 ok&=KeWaitForSingleObject(event,0,0,0,&now)==0;
 ok&=KeResetEvent(event)==1;
 ok&=KeResetEvent(event)==0;
 ok&=KeWaitForSingleObject(event,0,0,0,&now)==258;
 if(ok){
  *(uint32_t*)(uintptr_t)request->system_buffer^=0x5aa5fe23u;
  request->io_status.information=4;
 }
 int32_t status=ok?0:(int32_t)0xc000003eu;
 request->io_status.result.status=status;
 IofCompleteRequest(request,0);
 return status;
}
int32_t DriverEntry(wdm1413_driver_object *driver,const void *path){
 (void)path;
 driver->major_function[14]=(uintptr_t)control;
 return 0;
}
