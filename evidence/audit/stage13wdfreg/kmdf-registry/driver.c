#include <stdint.h>
#include <engine/windows/wdm1413.h>
typedef struct {uint32_t size;const uint16_t *name;uint32_t major,minor,build,count;const void *const **table;void *module;} bind_info;
typedef struct {uint32_t size;uintptr_t add,unload;uint32_t flags,tag;} config;
__declspec(dllimport) int32_t WdfVersionBind(wdm1413_driver_object *,const wdm1413_unicode_string *,const bind_info *,void **);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,int8_t);
static const void *const *table;
static void *globals;
static const bind_info info={sizeof(info),L"KmdfLibrary",1,15,0,444,&table,0};
static wdm1413_driver_object *driver;
static uint64_t owner,device;
static uint32_t value;
static uint16_t test_number[]=L"TestNumberTAIL";
static const uint16_t wrong_type[]=L"WrongType",missing[]=L"MissingValue";
static int32_t query(uint64_t key,const uint16_t *name,unsigned units,uint32_t *out){
 const wdm1413_unicode_string text={.length=units*2,.maximum_length=units*2,.buffer=(uintptr_t)name};
 return ((int32_t (*)(void *,uint64_t,const wdm1413_unicode_string *,uint32_t *))table[240])(globals,key,&text,out);
}
static int32_t dispatch(wdm1413_device_object *wdm,wdm1413_irp *irp){
 (void)wdm;
 *(uint32_t *)(uintptr_t)irp->system_buffer=value;
 irp->io_status.result.status=0;
 irp->io_status.information=4;
 IofCompleteRequest(irp,0);
 return 0;
}
static int32_t add(uint64_t handle,uint64_t init){
 if(handle!=owner||!init)return (int32_t)0xc000003eu;
 const int32_t error=(int32_t)0xc000003eu;
 int32_t (*open)(void *,uint64_t,unsigned,unsigned,void *,uint64_t *)=(void *)table[125];
 void (*close)(void *,uint64_t)=(void *)table[231];
 uint64_t key=9;
 if(open(globals,init,1,2,0,&key)!=(int32_t)0xc0000022u||key||
    open(globals,init,1,0x80000000u,0,&key)||!key)return error;
 uint32_t untouched=63;
 if(query(key,missing,12,&untouched)!=(int32_t)0xc0000034u||untouched!=63||
    query(key,wrong_type,9,&untouched)!=(int32_t)0xc0000024u||untouched!=63||
    query(key,test_number,10,&value)||value!=0xa47319deu)return error;
 close(globals,key);
 if(query(key,test_number,10,&untouched)!=(int32_t)0xc0000008u||untouched!=63)return error;
 if(((int32_t (*)(void *,uint64_t *,const void *,uint64_t *))table[75])(globals,&init,0,&device))return error;
 uint64_t reopened=0;
 if(((int32_t (*)(void *,uint64_t,unsigned,unsigned,void *,uint64_t *))table[48])(globals,device,1,1,0,&reopened)||
    !reopened||reopened==key||query(reopened,test_number,10,&untouched)||untouched!=value)return error;
 /* Leave this handle live so ordinary private-device teardown has to close it. */
 driver->major_function[14]=(uintptr_t)dispatch;
 return 0;
}
int32_t DriverEntry(wdm1413_driver_object *object,wdm1413_unicode_string *registry){
 if(WdfVersionBind(object,registry,&info,&globals)||!globals||!table)return (int32_t)0xc000003eu;
 driver=object;
 const config cfg={sizeof(cfg),(uintptr_t)add,0,0,0x444b4d44};
 return ((int32_t (*)(void *,wdm1413_driver_object *,const wdm1413_unicode_string *,const void *,const config *,uint64_t *))table[116])(globals,object,registry,0,&cfg,&owner);
}
void *volatile relocation_anchor=(void*)DriverEntry;
