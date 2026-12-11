#include <engine/windows/wdm1413.h>
__declspec(dllimport) int32_t EtwActivityIdControl(unsigned,void *);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request){
 (void)device;
 uint64_t *buffer=(void *)(uintptr_t)request->system_buffer;
 uint64_t current[2],created[2],previous[2];
 int32_t status=(int32_t)0xc000003eu;
 if(EtwActivityIdControl(1,current)==0&&current[0]==buffer[0]&&current[1]==buffer[1]&&
    EtwActivityIdControl(3,created)==0&&EtwActivityIdControl(5,previous)==0&&
    previous[0]==current[0]&&previous[1]==current[1]&&
    EtwActivityIdControl(1,buffer)==0&&(buffer[0]!=created[0]||buffer[1]!=created[1])&&
    (buffer[0]!=current[0]||buffer[1]!=current[1])&&
    EtwActivityIdControl(9,previous)==(int32_t)0xc000000du){
  request->io_status.information=16;
  status=0;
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
