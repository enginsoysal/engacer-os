#include <engine/windows/wdm1413.h>
__declspec(dllimport) uint8_t SeSinglePrivilegeCheck(uint64_t,int8_t);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
static unsigned verify(void){
 static const uint64_t privileges[]={0,10,20,UINT64_C(0x415ea40920cdaef1)};
 for(unsigned i=0;i<sizeof(privileges)/sizeof(*privileges);i++)
  if(SeSinglePrivilegeCheck(privileges[i],1)||SeSinglePrivilegeCheck(privileges[i],0))
   return 0;
 return 1;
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
