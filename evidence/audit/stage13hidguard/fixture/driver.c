#include <engine/windows/wdm1413.h>
__declspec(dllimport) void KeInitializeGuardedMutex(void *);
__declspec(dllimport) void KeAcquireGuardedMutex(void *);
__declspec(dllimport) void KeReleaseGuardedMutex(void *);
__declspec(dllimport) uint8_t KeAreApcsDisabled(void);
__declspec(dllimport) uint8_t KeGetCurrentIrql(void);
__declspec(dllimport) void KeInitializeEvent(void *,unsigned,uint8_t);
__declspec(dllimport) int32_t KeSetEvent(void *,int32_t,uint8_t);
__declspec(dllimport) int32_t KeWaitForSingleObject(void *,unsigned,int8_t,uint8_t,const int64_t *);
__declspec(dllimport) void *IoAllocateWorkItem(wdm1413_device_object *);
__declspec(dllimport) void IoQueueWorkItem(void *,void (*)(wdm1413_device_object *,void *),unsigned,void *);
__declspec(dllimport) void IoFreeWorkItem(void *);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
static uint64_t mutex[7],started[3],finished[3];
static unsigned observed;
static void contender(wdm1413_device_object *device,void *item){
 (void)device;
 KeSetEvent(started,0,0);
 KeAcquireGuardedMutex(mutex);
 if(KeGetCurrentIrql()==1&&KeAreApcsDisabled())observed=1;
 KeReleaseGuardedMutex(mutex);
 if(KeGetCurrentIrql()||KeAreApcsDisabled())observed=2;
 IoFreeWorkItem(item);
 KeSetEvent(finished,0,0);
}
static unsigned verify(wdm1413_device_object *device){
 const int64_t short_wait=-100000,long_wait=-5000000;
 KeInitializeGuardedMutex(mutex);
 if((uint32_t)mutex[0]!=1||mutex[1]||mutex[4]!=(uintptr_t)&mutex[4]||mutex[5]!=mutex[4])return 0;
 KeInitializeEvent(started,0,0);
 KeInitializeEvent(finished,0,0);
 void *item=IoAllocateWorkItem(device);
 if(!item)return 0;
 KeAcquireGuardedMutex(mutex);
 unsigned ok=KeGetCurrentIrql()==1&&KeAreApcsDisabled()&&mutex[1];
 IoQueueWorkItem(item,contender,1,item);
 ok&=KeWaitForSingleObject(started,0,0,0,&long_wait)==0;
 ok&=KeWaitForSingleObject(finished,0,0,0,&short_wait)==258;
 KeReleaseGuardedMutex(mutex);
 ok&=KeWaitForSingleObject(finished,0,0,0,&long_wait)==0&&observed==1;
 return ok&&!KeGetCurrentIrql()&&!KeAreApcsDisabled()&&(uint32_t)mutex[0]==1&&!mutex[1];
}
static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request){

 int32_t status=verify(device)?0:(int32_t)0xc000003eu;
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
