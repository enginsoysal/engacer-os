#include <engine/windows/wdm1413.h>
__declspec(dllimport) void KeInitializeTimer(void *);
__declspec(dllimport) void KeInitializeTimerEx(void *,unsigned);
__declspec(dllimport) uint8_t KeSetTimer(void *,int64_t,const void *);
__declspec(dllimport) uint8_t KeCancelTimer(void *);
__declspec(dllimport) int32_t KeWaitForSingleObject(void *,unsigned,int8_t,uint8_t,const int64_t *);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
static uint64_t notification[8],synchronization[8];
static unsigned verify(void){
 const int64_t immediate=0,short_wait=-1000000,too_short=-100000;
 KeInitializeTimer(notification);
 if(KeCancelTimer(notification)||KeSetTimer(notification,-10000000,0)!=0||
    KeSetTimer(notification,-20000000,0)!=1||KeCancelTimer(notification)!=1||
    KeCancelTimer(notification)!=0||KeWaitForSingleObject(notification,0,0,0,&too_short)!=258)
  return 0;
 if(KeSetTimer(notification,-300000,0)||
    KeWaitForSingleObject(notification,0,0,0,&immediate)!=258||
    KeWaitForSingleObject(notification,0,0,0,&short_wait)||
    KeWaitForSingleObject(notification,0,0,0,&immediate)||KeCancelTimer(notification))
  return 0;
 KeInitializeTimerEx(synchronization,1);
 return !KeSetTimer(synchronization,0,0)&&
        !KeWaitForSingleObject(synchronization,0,0,0,&short_wait)&&
        KeWaitForSingleObject(synchronization,0,0,0,&immediate)==258;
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
