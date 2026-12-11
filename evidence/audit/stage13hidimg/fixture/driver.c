#include <engine/windows/wdm1413.h>
__declspec(dllimport) const void *IoGetRequestorProcess(const wdm1413_irp*);
__declspec(dllimport) const char *PsGetProcessImageFileName(const void*);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp*,uint8_t);
static int32_t control(wdm1413_device_object *device,wdm1413_irp *request){
 (void)device;
 const char *name=PsGetProcessImageFileName(IoGetRequestorProcess(request));
 static const char expected[]="7zFM.exe";
 int ok=name&&!PsGetProcessImageFileName(0);
 if(name)for(unsigned i=0;i<sizeof(expected);i++)ok&=name[i]==expected[i];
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
