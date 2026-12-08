#include <engine/windows/wdm1413.h>
__declspec(dllimport) int32_t RtlFindMessage(uint64_t,unsigned,unsigned,unsigned,const void **);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request){
 const wdm1413_driver_object *driver=(void *)(uintptr_t)device->driver_object;
 const void *entry=0;
 int32_t status=RtlFindMessage(driver->driver_start,11,0x409,0x7b1a,&entry);
 static const uint16_t expected[]=L"Queue ready";
 if(!status){
  const uint16_t *words=entry;
  if(!words||words[0]!=4+sizeof(expected)||words[1]!=1)status=(int32_t)0xc000003eu;
  if(words)for(unsigned i=0;i<sizeof(expected)/2;i++)
   if(words[i+2]!=expected[i])status=(int32_t)0xc000003eu;
  const void *untouched=entry;
  if(RtlFindMessage(driver->driver_start,11,0x409,0x7b1b,&entry)!=(int32_t)0xc0000109u||
     entry!=untouched||
     RtlFindMessage(driver->driver_start,11,0x40c,0x7b1a,&entry)!=(int32_t)0xc0000204u||
     entry!=untouched)status=(int32_t)0xc000003eu;
 }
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
