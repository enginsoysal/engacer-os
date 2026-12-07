#include <stdint.h>
#include <engine/windows/wdm1413.h>
typedef struct {uint32_t size;const uint16_t *name;uint32_t major,minor,build,count;const void *const **table;void *module;} bind_info;
typedef struct {uint32_t size;uintptr_t add,unload;uint32_t flags,tag;} config;
typedef struct {uint32_t size;uintptr_t create,close,cleanup;uint32_t forward,file_class;} file_config;
typedef struct context_type {
 uint32_t size;
 const char *name;
 uint64_t bytes;
 const struct context_type *unique;
 uintptr_t get_unique;
} context_type;
typedef struct {
 uint32_t size;
 uintptr_t cleanup,destroy;
 uint32_t execution,synchronization;
 uint64_t parent,override;
 const context_type *context;
} object_attributes;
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
static const context_type req_type={sizeof(req_type),"Req",48,&req_type,0};
static const context_type dev_type={sizeof(dev_type),"Dev",448,&dev_type,0};
static uint64_t *context(uint64_t obj,const context_type *kind){
 return ((uint64_t *(*)(void *,uint64_t,const context_type *))table[202])(globals,obj,kind);
}
static void request_cleanup(uint64_t obj){
 uint64_t *data=context(obj,&req_type);
 if(data&&obj==request_handle&&data[5]==0x679fe2&&events==1)events=12;
}
static void request_destroy(uint64_t obj){
 uint64_t *data=context(obj,&req_type);
 if(data&&obj==request_handle&&data[5]==0x679fe2&&events==12)events=123;
}
static void device_cleanup(uint64_t obj){
 uint64_t *data=context(obj,&dev_type);
 if(data&&obj==device&&data[55]==0x65498&&(events==123456||events==123))events=events*10+7;
}
static void device_destroy(uint64_t obj){
 uint64_t *data=context(obj,&dev_type);
 if(data&&obj==device&&data[55]==0x65498&&(events==1234567||events==1237))events=events*10+8;
}
static void on_create(uint64_t dev,uint64_t request,uint64_t file){
 void (*complete)(void *,uint64_t,int32_t)=(void *)table[263];
 uint64_t *d=context(dev,&dev_type),*r=context(request,&req_type);
 if(dev!=device||!request||!file||request==file||file_device(file)!=dev||
    request_file(request)!=file||!d||!r||d==r||d[0]||d[55]||r[0]||r[5]||
    context(dev,&req_type)||context(request,&dev_type)||context(request+99,&req_type)){
  complete(globals,request,(int32_t)0xc000003eu);return;
 }
 events=1;
 file_handle=file;
 request_handle=request;
 d[55]=0x65498;
 r[5]=0x679fe2;
 complete(globals,request,mode==1?(int32_t)0xc0000022u:0);
}
static void on_cleanup(uint64_t file){
 if(file==file_handle&&file_device(file)==device&&events==1234)events=12345;
}
static void on_close(uint64_t file){
 if(file==file_handle&&file_device(file)==device&&events==12345)events=123456;
}
static int32_t dispatch(wdm1413_device_object *wdm,wdm1413_irp *irp){
 (void)wdm;
 int32_t status=(int32_t)0xc000003eu;
 uint64_t *d=context(device,&dev_type);
 if(events==123&&file_device(file_handle)==device&&!context(request_handle,&req_type)&&d&&d[55]==0x65498){
  events=1234;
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
 object_attributes ra={sizeof(ra),(uintptr_t)request_cleanup,(uintptr_t)request_destroy,1,1,0,0,&req_type};
 object_attributes da={sizeof(da),(uintptr_t)device_cleanup,(uintptr_t)device_destroy,1,1,0,0,&dev_type};
 if(mode==2)ra.override=1;
 if(mode==3)da.override=1;
 ((void (*)(void *,uint64_t,uint8_t))table[62])(globals,init,1);
 ((void (*)(void *,uint64_t,const object_attributes *))table[72])(globals,init,&ra);
 ((void (*)(void *,uint64_t,const file_config *,const void *))table[71])(globals,init,&attributes,0);
 int32_t status=((int32_t (*)(void *,uint64_t *,const void *,uint64_t *))table[75])(globals,&init,&da,&device);
 driver->major_function[14]=(uintptr_t)dispatch;
 return status;
}
static void unload(uint64_t handle){
 if(handle==owner&&!file_device(file_handle)&&!request_file(request_handle)&&!context(device,&dev_type))
  DbgPrintEx(77,0,"CTX mode=%u events=%u\n",mode,events);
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
