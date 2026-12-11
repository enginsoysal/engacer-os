#include <engine/windows/wdm1413.h>
__declspec(dllimport) const void *IoGetRequestorProcess(const wdm1413_irp *);
__declspec(dllimport) int32_t IoIncrementKeepAliveCount(const wdm1413_file_object *,const void *);
__declspec(dllimport) int32_t IoDecrementKeepAliveCount(const wdm1413_file_object *,const void *);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
static const uint8_t sequence[]={0,14,18,2};
static unsigned phase;
static wdm1413_file_object *opened;
static const struct {uint32_t marker;} cookie={0x35fcd117u};
static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request){
 const int32_t unsupported=(int32_t)0xc00000bbu,invalid=(int32_t)0xc000000du;
 wdm1413_io_stack *stack=(void *)(uintptr_t)request->current_stack;
 wdm1413_file_object *file=(void *)(uintptr_t)stack->file_object;
 const void *process=IoGetRequestorProcess(request);
 int32_t status=(int32_t)0xc000003eu;
 if(phase<4&&stack->major_function==sequence[phase]&&file&&process&&
    request->original_file_object==(uintptr_t)file&&file->type==5&&
    file->size==sizeof(*file)&&file->device_object==(uintptr_t)device){
  if(phase==0&&file->fs_context==0&&IoIncrementKeepAliveCount(file,process)==unsupported&&
     IoIncrementKeepAliveCount(0,process)==invalid){
   opened=file;
   file->fs_context=(uintptr_t)&cookie;
   status=0;
  }
  if(phase&&file==opened&&file->fs_context==(uintptr_t)&cookie){
   status=0;
   if(phase==1){
    *(uint32_t *)(uintptr_t)request->system_buffer^=0x5aa5fe23u;
    request->io_status.information=4;
   }
   if(phase==2&&IoDecrementKeepAliveCount(file,process)!=unsupported)status=(int32_t)0xc000003eu;
   if(phase==3){
    file->fs_context=0;
    opened=0;
   }
  }
  ++phase;
 }
 request->io_status.result.status=status;
 IofCompleteRequest(request,0);
 return status;
}
static void unload(wdm1413_driver_object *driver){
 (void)driver;
 if(phase!=4||opened)__builtin_trap();
}
int32_t DriverEntry(wdm1413_driver_object *driver,const void *path){
 (void)path;
 for(unsigned i=0;i<sizeof(sequence);i++)driver->major_function[sequence[i]]=(uintptr_t)dispatch;
 driver->driver_unload=(uintptr_t)unload;
 return 0;
}
