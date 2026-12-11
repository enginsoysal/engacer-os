#include <engine/windows/wdm1413.h>

typedef void (*dpc_callback)(void *,void *,void *,void *);
__declspec(dllimport) void KeInitializeDpc(void *,dpc_callback,void *);
__declspec(dllimport) uint8_t KeInsertQueueDpc(void *,void *,void *);
__declspec(dllimport) uint8_t KeIsExecutingDpc(void);
__declspec(dllimport) uint8_t KeGetCurrentIrql(void);
__declspec(dllimport) void KeInitializeEvent(void *,unsigned,uint8_t);
__declspec(dllimport) int32_t KeSetEvent(void *,int32_t,uint8_t);
__declspec(dllimport) int32_t KeWaitForSingleObject(void *,unsigned,int8_t,uint8_t,const int64_t *);
__declspec(dllimport) void KeInitializeMutex(void *,unsigned);
__declspec(dllimport) int32_t KeReleaseMutex(void *,uint8_t);
__declspec(dllimport) int32_t IofCompleteRequest(wdm1413_irp *,uint8_t);

static uint64_t dpc_a[8],dpc_b[8],done[8],mutex[8];
static unsigned errors;
static const uintptr_t context_a=0x3157a911u,context_b=0x8462c30du;
static const uintptr_t argument_a=0x14ac7853u,argument_b=0x92e4b761u;
static const uintptr_t replacement_a=0x55aa55aau,replacement_b=0xaa55aa55u;

static void check_dpc(void *object,void *context,void *arg1,void *arg2,
                      const void *expected_object,const void *expected_context,
                      const void *expected_a,const void *expected_b){
 if(object!=expected_object||context!=expected_context||
    arg1!=expected_a||arg2!=expected_b||!KeIsExecutingDpc()||KeGetCurrentIrql()!=2)
  __atomic_store_n(&errors,1,__ATOMIC_RELEASE);
}

static void callback_a(void *object,void *context,void *arg1,void *arg2){
 check_dpc(object,context,arg1,arg2,dpc_a,(void *)&context_a,(void *)&argument_a,(void *)&argument_b);
 if(!KeInsertQueueDpc(dpc_b,(void *)&argument_a,(void *)&argument_b)||
    KeInsertQueueDpc(dpc_b,(void *)&replacement_a,(void *)&replacement_b))
  __atomic_store_n(&errors,1,__ATOMIC_RELEASE);
}

static void callback_b(void *object,void *context,void *arg1,void *arg2){
 check_dpc(object,context,arg1,arg2,dpc_b,(void *)&context_b,(void *)&argument_a,(void *)&argument_b);
 if(KeSetEvent(done,0,0)!=0||KeSetEvent(done,0,0)!=1)
  __atomic_store_n(&errors,1,__ATOMIC_RELEASE);
}

static unsigned verify(void){
 const int64_t timeout=-50000000;
 __atomic_store_n(&errors,0,__ATOMIC_RELEASE);
 KeInitializeEvent(done,0,0);
 KeInitializeDpc(dpc_a,callback_a,(void *)&context_a);
 KeInitializeDpc(dpc_b,callback_b,(void *)&context_b);
 if(!KeInsertQueueDpc(dpc_a,(void *)&argument_a,(void *)&argument_b))return 1;
 if(KeWaitForSingleObject(done,0,0,0,&timeout))return 2;
 if(__atomic_load_n(&errors,__ATOMIC_ACQUIRE))return 3;
 KeInitializeMutex(mutex,0);
 if(KeWaitForSingleObject(mutex,0,0,0,&timeout)||KeWaitForSingleObject(mutex,0,0,0,&timeout))return 4;
 if(KeReleaseMutex(mutex,0)!=1||KeReleaseMutex(mutex,0)!=0)return 5;
 return KeIsExecutingDpc()?6:0;
}

static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request){
 (void)device;
 unsigned result=verify();
 if(!result){
  *(uint32_t *)(uintptr_t)request->system_buffer^=0x5aa5fe23u;
  request->io_status.information=4;
 }
 int32_t status=result?(int32_t)0xc000003eu:0;
 request->io_status.result.status=status;
 IofCompleteRequest(request,0);
 return status;
}

int32_t DriverEntry(wdm1413_driver_object *driver,const void *path){
 (void)path;
 driver->major_function[14]=(uintptr_t)dispatch;
 return 0;
}
