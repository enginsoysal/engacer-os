#include <engine/windows/wdm1413.h>
typedef struct {uint32_t length;uint64_t root;const wdm1413_unicode_string *name;uint32_t flags;uintptr_t sd,sq;} attrs;
__declspec(dllimport) int32_t ZwOpenKey(uint64_t*,unsigned,const attrs*);
__declspec(dllimport) int32_t ZwQueryValueKey(uint64_t,const wdm1413_unicode_string*,unsigned,void*,unsigned,unsigned*);
__declspec(dllimport) int32_t ZwSetValueKey(uint64_t,const wdm1413_unicode_string*,unsigned,unsigned,const void*,unsigned);
__declspec(dllimport) int32_t ZwClose(uint64_t);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp*,uint8_t);
static const uint16_t key[]=L"\\Registry\\Machine\\Software\\EngacerFixture";
static const uint16_t value[]=L"Probe";
typedef struct {
 void *routine;
 uint32_t flags;
 const uint16_t *name;
 void *context;
 uint32_t default_type;
 const void *default_data;
 uint32_t default_length;
} query_entry;
__declspec(dllimport) int32_t RtlQueryRegistryValues(unsigned,const void *,const query_entry *,void *,void *);
static int32_t query(void){
 static const uint32_t fallback=0x5b63fe14u;
 uint32_t stored=0,absent=0;
 query_entry table[3]={
  {.flags=0x134,.name=value,.context=&stored,.default_type=0x04000000},
  {.flags=0x130,.name=L"MissingValue",.context=&absent,.default_type=0x04000004,
   .default_data=&fallback,.default_length=4},
  {0}
 };
 int32_t status=RtlQueryRegistryValues(0,key,table,0,0);
 if(status)return status;
 if(stored!=0xf295b1a3u||absent!=fallback)return (int32_t)0xc000003eu;
 table[0].default_type=0x07000000;
 stored=0x55555555;
 status=RtlQueryRegistryValues(0,key,table,0,0);
 if(status!=(int32_t)0xc0000024u||stored!=0x55555555)return (int32_t)0xc000003eu;
 wdm1413_unicode_string name={sizeof(key)-2,sizeof(key),0,(uintptr_t)key};
 wdm1413_unicode_string field={sizeof(value)-2,sizeof(value),0,(uintptr_t)value};
 attrs object={.length=sizeof(object),.name=&name,.flags=0x240};
 uint64_t handle=0;
 status=ZwOpenKey(&handle,3,&object);
 if(status)return status;
 const uint32_t replacement=0x7d12ac4eu;
 status=ZwSetValueKey(handle,&field,0,4,&replacement,sizeof(replacement));
 if(ZwClose(handle)&&!status)status=(int32_t)0xc000003eu;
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
void *volatile relocation_anchor=(void *)DriverEntry;
