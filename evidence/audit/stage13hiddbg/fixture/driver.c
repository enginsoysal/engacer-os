#include <engine/windows/wdm1413.h>
__declspec(dllimport) int32_t DbgPrint(const char *,...);
__declspec(dllimport) int32_t DbgPrintEx(unsigned,unsigned,const char *,...);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
static unsigned verify(void){
 return !DbgPrint("WDM-LEGACY %s %04X %d %%\n","guest",0xabdu,-17)&&
        !DbgPrintEx(0,0,"WDM-EX %I64u %c\n",4294967337ull,'Z')&&
        !DbgPrintEx(0,3,"WDM-FILTERED\n")&&
        DbgPrint("WDM-INVALID %q",17)==(int32_t)0xc00000bbu;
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
