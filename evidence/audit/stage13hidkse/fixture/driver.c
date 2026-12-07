#include <engine/windows/wdm1413.h>
__declspec(dllimport) int32_t KseQueryDeviceFlags(const void *,const void *,uint64_t *);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
static unsigned verify(void){
 const int32_t not_found=(int32_t)0xc0000225u;
 const uint64_t sentinel=UINT64_C(0xb8a5c13490db1572);
 const uint16_t identifier[]=L"USB\\VID_0403&PID_6001";
 const uint64_t provider[2]={UINT64_C(0x7798c1defaa5ef78),UINT64_C(0x385ac42bdc811e1e)};
 uint64_t flags=sentinel;
 return KseQueryDeviceFlags(identifier,provider,&flags)==not_found&&flags==sentinel&&
        KseQueryDeviceFlags(0,0,0)==not_found;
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
