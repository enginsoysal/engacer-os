#include <engine/windows/wdm1413.h>
__declspec(dllimport) int wcsncmp(const uint16_t *,const uint16_t *,size_t);
__declspec(dllimport) int _wcsnicmp(const uint16_t *,const uint16_t *,size_t);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
static unsigned verify(void){
 const uint16_t upper[]={0x015e,'A',0,1},lower[]={0x015e,'a',0,2};
 const uint16_t ended[]={0x015e,'A',0,2},longer[]={0x015e,'A',0xffff,0};
 return wcsncmp(upper,lower,1)==0&&wcsncmp(upper,lower,2)<0&&
        wcsncmp(lower,upper,2)>0&&wcsncmp(upper,ended,4)==0&&
        wcsncmp(upper,longer,3)<0&&wcsncmp(longer,upper,3)>0&&
        wcsncmp(0,0,0)==0&&_wcsnicmp(upper,lower,4)==0;
}
static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request){
 (void)device;
 int32_t status=verify()?0:(int32_t)0xc000003eu;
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
