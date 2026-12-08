#include <engine/windows/wdm1413.h>
__declspec(dllimport) wdm1413_device_object *IoGetLowerDeviceObject(wdm1413_device_object *);
__declspec(dllimport) intptr_t ObfDereferenceObject(const void *);
__declspec(dllimport) wdm1413_irp *IoAllocateIrp(int8_t,uint8_t);
__declspec(dllimport) void IoFreeIrp(wdm1413_irp *);
__declspec(dllimport) void ExFreePoolWithTag(void *,uint32_t);
__declspec(dllimport) int32_t IofCallDriver(wdm1413_device_object *,wdm1413_irp *);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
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
    (request->io_status.information!=0)==(state->expected==0);
 return (int32_t)0xc0000016u;
}
static unsigned send(wdm1413_device_object *device,wdm1413_device_object *pdo,
                    unsigned kind,unsigned cancel,int32_t expected,wdm1413_irp *outer){
 wdm1413_irp *irp=IoAllocateIrp(1,0);
 if(!irp)return 0;
 completion_state state={irp,expected,0,0};
 wdm1413_io_stack *lower=(wdm1413_io_stack *)(uintptr_t)irp->current_stack-1;
 lower->major_function=27;
 lower->minor_function=0x13;
 lower->parameters.reserved_parameters[0]=kind;
 lower->completion_routine=(uintptr_t)completed;
 lower->control=expected==0?0x40:cancel?0x20:0x80;
 lower->context=(uintptr_t)&state;
 irp->cancel=(uint8_t)cancel;
 unsigned valid=IofCallDriver(device,irp)==(int32_t)0xc000000du&&state.called==0&&irp->current_location==2;
 int32_t actual=IofCallDriver(pdo,irp);
 valid&=actual==expected&&state.called==1&&state.valid&&irp->current_location==2;
 if(!actual&&irp->io_status.information){
  const uint16_t *ids=(const void *)(uintptr_t)irp->io_status.information;
  uint16_t *buffer=(void *)(uintptr_t)outer->system_buffer;
  unsigned count=0;
  do{
   if(count==64){valid=0;break;}
   buffer[count]=ids[count];
   ++count;
  }while(count<2||buffer[count-1]||buffer[count-2]);
  if(valid)outer->io_status.information=count*2;
  ExFreePoolWithTag((void *)ids,0);
 }
 IoFreeIrp(irp);
 return valid;
}
static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request){
 wdm1413_device_object *pdo=IoGetLowerDeviceObject(device);
 int32_t status=(int32_t)0xc000003eu;
 if(pdo){
  if(send(device,pdo,1,0,0,request)&&send(device,pdo,4,0,(int32_t)0xc00000bbu,request)&&
     send(device,pdo,1,1,(int32_t)0xc0000120u,request))status=0;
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
