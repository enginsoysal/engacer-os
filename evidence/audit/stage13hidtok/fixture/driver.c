#include <engine/windows/wdm1413.h>
__declspec(dllimport) const void *IoGetRequestorProcess(const wdm1413_irp*);
__declspec(dllimport) const void *PsReferencePrimaryToken(const void*);
__declspec(dllimport) void PsDereferencePrimaryToken(const void*);
__declspec(dllimport) int32_t SeQuerySessionIdToken(const void*,uint32_t*);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp*,uint8_t);
static int32_t control(wdm1413_device_object *device,wdm1413_irp *request){
 (void)device;
 const void *origin=IoGetRequestorProcess(request);
 const void *token=origin?PsReferencePrimaryToken(origin):0;
 uint32_t live=0,invalid=0;
 int32_t status=token?SeQuerySessionIdToken(token,&live):(int32_t)0xc0000001u;
 if(token)PsDereferencePrimaryToken(token);
 if(status||IoGetRequestorProcess(0)||PsReferencePrimaryToken(0)||
    SeQuerySessionIdToken(token,&invalid)!=(int32_t)0xc0000008u||invalid)
  status=(int32_t)0xc000003eu;
 if(!status){
  *(uint32_t*)(uintptr_t)request->system_buffer=live;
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
