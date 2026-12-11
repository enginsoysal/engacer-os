#include <engine/windows/wdm1413.h>
#include <stdarg.h>
__declspec(dllimport) int _vsnwprintf(uint16_t *,size_t,const uint16_t *,va_list);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
static int render(uint16_t *output,size_t count,const uint16_t *pattern,...){
 va_list args;
 va_start(args,pattern);
 int result=_vsnwprintf(output,count,pattern,args);
 va_end(args);
 return result;
}
static unsigned verify(void){
 uint16_t actual[32];
 static const uint16_t expected[]=L"Å:-17:00002AF1:73";
 if(render(actual,32,L"%ls:%d:%08X:%I64u",L"Å",-17,0x2af1u,73ull)!=(int)(sizeof(expected)/2-1))
  return 0;
 for(unsigned i=0;i<sizeof(expected)/2;i++)if(actual[i]!=expected[i])return 0;
 actual[4]=0x1234;
 return render(actual,4,L"%ls",L"abcdef")==-1&&
        actual[0]=='a'&&actual[1]=='b'&&actual[2]=='c'&&actual[3]=='d'&&actual[4]==0x1234;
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
