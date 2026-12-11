#include <engine/windows/wdm1413.h>
__declspec(dllimport) wdm1413_device_object *IoGetLowerDeviceObject(wdm1413_device_object *);
__declspec(dllimport) intptr_t ObfDereferenceObject(const void *);
__declspec(dllimport) wdm1413_irp *IoAllocateIrp(int8_t,uint8_t);
__declspec(dllimport) void IoReuseIrp(wdm1413_irp *,int32_t);
__declspec(dllimport) void IoFreeIrp(wdm1413_irp *);
__declspec(dllimport) void ExFreePoolWithTag(void *,uint32_t);
__declspec(dllimport) int32_t IofCallDriver(wdm1413_device_object *,wdm1413_irp *);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
__declspec(dllimport) uint8_t IoCancelIrp(wdm1413_irp *);
__declspec(dllimport) void IoReleaseCancelSpinLock(uint8_t);
static unsigned canceled_calls,canceled_valid;
static void canceled_callback(wdm1413_device_object *device,wdm1413_irp *request){
 ++canceled_calls;
 canceled_valid=!device&&request->cancel&&!request->cancel_routine;
 IoReleaseCancelSpinLock(request->cancel_irql);
}
typedef struct {
 wdm1413_irp *request;
 int32_t expected;
 unsigned called,valid;
} completion_state;
static int32_t completed(wdm1413_device_object *device,wdm1413_irp *request,void *context){
 completion_state *state=context;
 ++state->called;
 state->valid=device==0&&request==state->request&&request->current_location==2&&
    request->io_status.result.status==state->expected&&
    !request->io_status.information;
 return (int32_t)0xc0000016u;
}
static unsigned send(wdm1413_device_object *device,wdm1413_device_object *pdo,
                    unsigned power,unsigned cancel,int32_t expected){
 wdm1413_irp *irp=IoAllocateIrp(1,0);
 if(!irp)return 0;
 const int32_t canceled=(int32_t)0xc0000120u;
 wdm1413_io_stack *old=(wdm1413_io_stack *)(uintptr_t)irp->current_stack-1;
 old->major_function=0x16;
 old->minor_function=2;
 old->parameters.power.type=1;
 old->parameters.power.state=4;
 canceled_calls=canceled_valid=0;
 irp->cancel_routine=(uintptr_t)canceled_callback;
 if(!IoCancelIrp(irp)||IoCancelIrp(irp)||canceled_calls!=1||!canceled_valid){
  IoFreeIrp(irp);
  return 0;
 }
 if(IofCallDriver(pdo,irp)!=canceled){IoFreeIrp(irp);return 0;}
 irp->io_status.information=7719;
 const uint16_t size=irp->size;
 const uintptr_t stack=irp->current_stack;
 IoReuseIrp(irp,(int32_t)0xc000003eu);
 if(irp->size!=size||irp->stack_count!=1||irp->current_location!=2||
    irp->current_stack!=stack||irp->cancel||irp->io_status.information||
    irp->io_status.result.status!=(int32_t)0xc000003eu||
    old->major_function||old->minor_function||old->parameters.power.state||old->device_object){
  IoFreeIrp(irp);
  return 0;
 }
 completion_state state={irp,expected,0,0};
 wdm1413_io_stack *lower=(wdm1413_io_stack *)(uintptr_t)irp->current_stack-1;
 lower->major_function=0x16;
 lower->minor_function=2;
 lower->parameters.power.type=1;
 lower->parameters.power.state=power;
 lower->completion_routine=(uintptr_t)completed;
 lower->control=expected==0?0x40:cancel?0x20:0x80;
 lower->context=(uintptr_t)&state;
 irp->cancel=(uint8_t)cancel;
 unsigned valid=IofCallDriver(device,irp)==(int32_t)0xc000000du&&state.called==0&&irp->current_location==2;
 int32_t actual=IofCallDriver(pdo,irp);
 valid&=actual==expected&&state.called==1&&state.valid&&irp->current_location==2;
 IoFreeIrp(irp);
 return valid;
}
static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request){
 wdm1413_device_object *pdo=IoGetLowerDeviceObject(device);
 int32_t status=(int32_t)0xc000003eu;
 if(pdo){
  unsigned power=*(const uint32_t *)(uintptr_t)request->system_buffer;
  unsigned cancel=power==0;
  int32_t expected=cancel?(int32_t)0xc0000120u:power==2?(int32_t)0xc00000bbu:0;
  if(send(device,pdo,cancel?4:power,cancel,expected))status=0;
  ObfDereferenceObject(pdo);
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
void *volatile relocation_anchor=(void *)DriverEntry;
