#include <stdint.h>
#include <engine/windows/wdm1413.h>
typedef struct {uint32_t size;const uint16_t *name;uint32_t major,minor,build,count;const void *const **table;void *module;} bind_info;
typedef struct {uint32_t size;uintptr_t add,unload;uint32_t flags,tag;} config;
typedef struct {uint32_t size;uintptr_t create,close,cleanup;uint32_t forward,file_class;} file_config;
__declspec(dllimport) int32_t WdfVersionBind(wdm1413_driver_object *,const wdm1413_unicode_string *,const bind_info *,void **);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,int8_t);
__declspec(dllimport) int32_t DbgPrintEx(unsigned,unsigned,const char *,...);
static const void *const *table;
static void *globals;
static const bind_info info={sizeof(info),L"KmdfLibrary",1,15,0,444,&table,0};
static wdm1413_driver_object *driver;
static uint64_t owner,device,file_handle,request_handle;
static unsigned events,mode;
static uint64_t file_device(uint64_t file){
 return ((uint64_t (*)(void *,uint64_t))table[139])(globals,file);
}
static uint64_t request_file(uint64_t request){
 return ((uint64_t (*)(void *,uint64_t))table[277])(globals,request);
}
static void on_create(uint64_t dev,uint64_t request,uint64_t file){
 const wdm1413_unicode_string *name=((const wdm1413_unicode_string *(*)(void *,uint64_t))table[137])(globals,file);
 void (*complete)(void *,uint64_t,int32_t)=(void *)table[263];
 void (*complete_info)(void *,uint64_t,int32_t,uint64_t)=(void *)table[265];
 if(dev!=device||!request||!file||request==file||file_device(file)!=dev||
    file_device(file+99)||request_file(request)!=file||request_file(request+99)||!name||name->length){
  complete(globals,request,(int32_t)0xc000003eu);return;
 }
 events=1;
 file_handle=file;
 request_handle=request;
 if(mode==4)return;
 complete(globals,request+100,(int32_t)0xc0000022u);
 complete_info(globals,request,mode==1?(int32_t)0xc0000022u:0,0);
 if(mode==2)complete(globals,request,0);
}
static void on_cleanup(uint64_t file){
 if(file==file_handle&&file_device(file)==device&&events==12)events=123;
}
static void on_close(uint64_t file){
 if(file==file_handle&&file_device(file)==device&&events==123)events=1234;
}
static int32_t dispatch(wdm1413_device_object *wdm,wdm1413_irp *irp){
 (void)wdm;
 int32_t status=(int32_t)0xc000003eu;
 if(events==1&&file_device(file_handle)==device&&!request_file(request_handle)){
  events=12;
  *(uint32_t *)(uintptr_t)irp->system_buffer^=0x9acf2628u;
  status=0;
 }
 irp->io_status.result.status=status;
 irp->io_status.information=status?0:4;
 IofCompleteRequest(irp,0);
 return status;
}
static int32_t add(uint64_t handle,uint64_t init){
 if(handle!=owner||!init)return (int32_t)0xc000003eu;
 file_config attributes={sizeof(attributes),(uintptr_t)on_create,(uintptr_t)on_close,(uintptr_t)on_cleanup,2,4};
 if(mode==3)attributes.create=1;
 ((void (*)(void *,uint64_t,const file_config *,const void *))table[71])(globals,init,&attributes,0);
 int32_t status=((int32_t (*)(void *,uint64_t *,const void *,uint64_t *))table[75])(globals,&init,0,&device);
 driver->major_function[14]=(uintptr_t)dispatch;
 return status;
}
static void unload(uint64_t handle){
 if(handle==owner&&!file_device(file_handle)&&!request_file(request_handle))
  DbgPrintEx(77,0,"FILE mode=%u events=%u\n",mode,events);
}
int32_t DriverEntry(wdm1413_driver_object *object,wdm1413_unicode_string *registry){
 if(WdfVersionBind(object,registry,&info,&globals)||!globals||!table)return (int32_t)0xc000003eu;
 driver=object;
 const wdm1413_device_object *wdm=(void *)(uintptr_t)object->device_object;
 mode=wdm->device_type-0x8000;
 const config cfg={sizeof(cfg),(uintptr_t)add,(uintptr_t)unload,0,0x444b4d44};
 return ((int32_t (*)(void *,wdm1413_driver_object *,const wdm1413_unicode_string *,const void *,const config *,uint64_t *))table[116])(globals,object,registry,0,&cfg,&owner);
}
void *volatile relocation_anchor=(void*)DriverEntry;
