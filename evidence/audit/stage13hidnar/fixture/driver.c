#include <engine/windows/wdm1413.h>
#include <stdarg.h>
__declspec(dllimport) int _vsnprintf(char *,size_t,const char *,va_list);
__declspec(dllimport) int32_t DbgPrintEx(unsigned,unsigned,const char *,...);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
static int render(char *output,size_t count,const char *pattern,...){
 va_list args;
 va_start(args,pattern);
 int result=_vsnprintf(output,count,pattern,args);
 va_end(args);
 return result;
}
static unsigned verify(void){
 char output[32];
 static const char expected[]="trace:-17:00002AF1:73";
 if(render(output,sizeof(output),"%s:%d:%08X:%I64u","trace",-17,0x2af1u,73ull)!=(int)sizeof(expected)-1)
  return 0;
 for(unsigned i=0;i<sizeof(expected);i++)if(output[i]!=expected[i])return 0;
 output[3]='!';
 unsigned valid=render(output,3,"%s","abcd")==-1&&output[0]=='a'&&output[1]=='b'&&output[2]=='c'&&output[3]=='!';
 valid&=render(output,3,"%s","xyz")==3&&output[0]=='x'&&output[1]=='y'&&output[2]=='z'&&output[3]=='!';
 output[0]='!';
 valid&=render(output,0,"%c",'X')==-1&&output[0]=='!';
 valid&=render(output,sizeof(output),"%q",1)==-1&&output[0]=='!';
 valid&=DbgPrintEx(0,0,"WDM-EX-RENDER %04X\n",0xbdu)==0;
 return valid;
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
