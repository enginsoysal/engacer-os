#include <engine/windows/wdm1413.h>
__declspec(dllimport) wdm1413_irp *IoAllocateIrp(int8_t,uint8_t);
__declspec(dllimport) void IoFreeIrp(wdm1413_irp *);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
static unsigned verify(void){
 wdm1413_irp *packets[17];
 unsigned count=0,valid=1;
 if(IoAllocateIrp(0,0)||IoAllocateIrp(-1,0)||IoAllocateIrp(127,0)||IoAllocateIrp(1,2))
  return 0;
 for(;count<17;count++){
  unsigned stacks=count%5+1;
  wdm1413_irp *request=IoAllocateIrp((int8_t)stacks,(uint8_t)(count&1));
  if(!request)break;
  packets[count]=request;
  unsigned size=sizeof(*request)+stacks*sizeof(wdm1413_io_stack);
  valid&=request->type==6&&request->size==size&&request->stack_count==(int)stacks&&
    request->current_location==(int)stacks+1&&request->current_stack==(uintptr_t)request+size&&
    request->reserved_thread_list[0]==(uintptr_t)request->reserved_thread_list&&
    request->reserved_thread_list[1]==(uintptr_t)request->reserved_thread_list;
  wdm1413_io_stack *stack=(void *)(request+1);
  for(unsigned i=0;i<stacks;i++){
   valid&=stack[i].major_function==0&&stack[i].device_object==0;
   stack[i].major_function=(uint8_t)(i+1);
  }
  for(unsigned i=0;i<count;i++)valid&=packets[i]!=request;
 }
 if(!count||count>=17)valid=0;
 while(count)IoFreeIrp(packets[--count]);
 wdm1413_irp *again=IoAllocateIrp(3,0);
 if(!again)return 0;
 wdm1413_io_stack *stack=(void *)(again+1);
 for(unsigned i=0;i<3;i++)valid&=stack[i].major_function==0;
 IoFreeIrp(again);
 return valid;
}
static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request){
 (void)device;
#ifdef FREE_INCOMING
 IoFreeIrp(request);
#endif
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
