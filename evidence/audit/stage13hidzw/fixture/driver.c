#include <engine/windows/wdm1413.h>
typedef struct {uint32_t length;uint64_t root;const wdm1413_unicode_string *name;uint32_t flags;uintptr_t sd,sq;} attrs;
__declspec(dllimport) int32_t ZwOpenKey(uint64_t*,unsigned,const attrs*);
__declspec(dllimport) int32_t ZwQueryValueKey(uint64_t,const wdm1413_unicode_string*,unsigned,void*,unsigned,unsigned*);
__declspec(dllimport) int32_t ZwSetValueKey(uint64_t,const wdm1413_unicode_string*,unsigned,unsigned,const void*,unsigned);
__declspec(dllimport) int32_t ZwClose(uint64_t);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp*,uint8_t);
static const uint16_t key[]=L"\\Registry\\Machine\\Software\\EngacerFixture";
static const uint16_t value[]=L"Probe";
static int32_t query(void){
 wdm1413_unicode_string name={sizeof(key)-2,sizeof(key),0,(uintptr_t)key};
 wdm1413_unicode_string field={sizeof(value)-2,sizeof(value),0,(uintptr_t)value};
 attrs object={.length=sizeof(object),.name=&name,.flags=0x240};
 uint64_t handle=0;
 int32_t status=ZwOpenKey(&handle,3,&object);
 if(status<0)return status;
 uint32_t output[4]={0}; unsigned needed=0;
 if(ZwQueryValueKey(handle,&field,2,0,0,&needed)!=(int32_t)0xc0000023u||needed!=16||
    ZwQueryValueKey(handle,&field,2,output,sizeof(output),&needed)||output[0]||
    output[1]!=4||output[2]!=4||output[3]!=0xf295b1a3u)status=(int32_t)0xc000003eu;
 uint32_t replacement=0x7d12ac4eu;
 if(!status)status=ZwSetValueKey(handle,&field,0,4,&replacement,sizeof(replacement));
 if(ZwClose(handle)||ZwQueryValueKey(handle,&field,2,output,sizeof(output),&needed)!=(int32_t)0xc0000008u)
  status=(int32_t)0xc000003eu;
 return status;
}
static int32_t control(wdm1413_device_object *device,wdm1413_irp *request){
 (void)device;
 request->io_status.result.status=query();
 IofCompleteRequest(request,0);
 return request->io_status.result.status;
}
int32_t DriverEntry(wdm1413_driver_object *driver,const void *path){
 (void)path;
 driver->major_function[14]=(uintptr_t)control;
 return 0;
}
