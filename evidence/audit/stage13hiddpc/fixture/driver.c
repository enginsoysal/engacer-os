#include <engine/windows/wdm1413.h>
__declspec(dllimport) void KeInitializeTimer(void *);
__declspec(dllimport) void KeInitializeTimerEx(void *,unsigned);
__declspec(dllimport) uint8_t KeSetTimer(void *,int64_t,const void *);
__declspec(dllimport) uint8_t KeCancelTimer(void *);
__declspec(dllimport) int32_t KeWaitForSingleObject(void *,unsigned,int8_t,uint8_t,const int64_t *);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
typedef void (*dpc_callback)(void *,void *,void *,void *);
__declspec(dllimport) void KeInitializeDpc(void *,dpc_callback,void *);
__declspec(dllimport) uint8_t KeIsExecutingDpc(void);
__declspec(dllimport) uint8_t KeGetCurrentIrql(void);
static uint64_t timer[8],settle[8],dpc[8];
static unsigned observed;
static unsigned context;
static void callback(void *object,void *arg,void *a,void *b){
 (void)a;
 (void)b;
 if(object==dpc&&arg==&context&&KeIsExecutingDpc()&&KeGetCurrentIrql()==2)
  __atomic_add_fetch(&observed,1,__ATOMIC_RELEASE);
 else
  __atomic_store_n(&observed,100,__ATOMIC_RELEASE);
}
static unsigned verify(void){
 const int64_t timeout=-3000000;
 KeInitializeTimer(timer);
 KeInitializeTimer(settle);
 KeInitializeDpc(dpc,callback,&context);
 if(KeIsExecutingDpc()||KeSetTimer(timer,-250000,dpc)||!KeCancelTimer(timer)||
    KeSetTimer(settle,-400000,0)||KeWaitForSingleObject(settle,0,0,0,&timeout)||
    __atomic_load_n(&observed,__ATOMIC_ACQUIRE))return 0;
 if(KeSetTimer(timer,-700000,dpc)||!KeSetTimer(timer,-400000,dpc)||
    KeWaitForSingleObject(timer,0,0,0,&timeout)||
    KeSetTimer(settle,-500000,0)||KeWaitForSingleObject(settle,0,0,0,&timeout))return 0;
 return __atomic_load_n(&observed,__ATOMIC_ACQUIRE)==1&&!KeIsExecutingDpc();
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
