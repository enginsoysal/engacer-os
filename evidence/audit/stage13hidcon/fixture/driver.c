#include <engine/windows/wdm1413.h>
__declspec(dllimport) int32_t IoGetRequestorSessionId(const wdm1413_irp*,uint32_t*);
__declspec(dllimport) uint32_t RtlGetActiveConsoleId(void);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp*,uint8_t);
static int32_t control(wdm1413_device_object *device,wdm1413_irp *request){
 (void)device;
 uint32_t live=0,invalid=0;
 int32_t status=IoGetRequestorSessionId(request,&live);
 if(status||IoGetRequestorSessionId(0,&invalid)!=(int32_t)0xc0000001u||invalid!=UINT32_MAX)
  status=(int32_t)0xc000003eu;
 const uint32_t console=RtlGetActiveConsoleId();
 if(console==UINT32_MAX||console!=live)status=(int32_t)0xc000003eu;
 if(!status){
  *(uint32_t*)(uintptr_t)request->system_buffer=console;
  request->io_status.information=4;
 }
 request->io_status.result.status=status;
 IofCompleteRequest(request,0);
 return status;
}
int32_t DriverEntry(wdm1413_driver_object *driver,const void *path){
 (void)path;
 driver->major_function[14]=(uintptr_t)control;
 return 0;
}
