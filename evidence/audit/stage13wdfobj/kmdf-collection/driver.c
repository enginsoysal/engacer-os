#include <stdint.h>
#include <engine/windows/wdm1413.h>
typedef struct {uint32_t size;const uint16_t *name;uint32_t major,minor,build,count;const void *const **table;void *module;} bind_info;
typedef struct {uint32_t size;uintptr_t add,unload;uint32_t flags,tag;} config;
typedef struct context_type {
 uint32_t size;const char *name;uint64_t bytes;const struct context_type *unique;uintptr_t get_unique;
} context_type;
typedef struct {
 uint32_t size;uintptr_t cleanup,destroy;uint32_t execution,synchronization;
 uint64_t parent,override;const context_type *context;
} object_attributes;
__declspec(dllimport) int32_t WdfVersionBind(wdm1413_driver_object *,const wdm1413_unicode_string *,const bind_info *,void **);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,int8_t);
__declspec(dllimport) int32_t DbgPrintEx(unsigned,unsigned,const char *,...);
static const void *const *table;
static void *globals;
static const bind_info info={sizeof(info),L"KmdfLibrary",1,15,0,444,&table,0};
static const context_type type={sizeof(type),"Counter",16,&type,0};
static wdm1413_driver_object *driver;
static uint64_t owner,device,main_collection,second_collection,first_object,second_object;
static unsigned events;
static uint64_t *context(uint64_t obj){
 return ((uint64_t *(*)(void *,uint64_t,const context_type *))table[202])(globals,obj,&type);
}
static void on_cleanup(uint64_t obj){
 uint64_t *data=context(obj);
 if(data&&obj==first_object&&data[0]==0x24&&events==0)events=1;
 if(data&&obj==second_object&&data[0]==0x70&&events==12)events=123;
}
static void on_destroy(uint64_t obj){
 uint64_t *data=context(obj);
 if(data&&obj==first_object&&data[0]==0x24&&events==1)events=12;
 if(data&&obj==second_object&&data[0]==0x70&&events==123)events=1234;
}
static int32_t dispatch(wdm1413_device_object *wdm,wdm1413_irp *irp){
 (void)wdm;
 int32_t status=(int32_t)0xc000003eu;
 if(events==12&&!context(first_object)&&context(second_object)){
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
 if(((int32_t (*)(void *,uint64_t *,const void *,uint64_t *))table[75])(globals,&init,0,&device))
  return (int32_t)0xc000003eu;
 int32_t (*collection)(void *,const object_attributes *,uint64_t *)=(void *)table[13];
 unsigned (*count)(void *,uint64_t)=(void *)table[14];
 int32_t (*append)(void *,uint64_t,uint64_t)=(void *)table[15];
 void (*remove)(void *,uint64_t,uint64_t)=(void *)table[16];
 void (*remove_at)(void *,uint64_t,unsigned)=(void *)table[17];
 uint64_t (*item)(void *,uint64_t,unsigned)=(void *)table[18];
 uint64_t (*first)(void *,uint64_t)=(void *)table[19];
 uint64_t (*last)(void *,uint64_t)=(void *)table[20];
 int32_t (*create)(void *,const object_attributes *,uint64_t *)=(void *)table[207];
 void (*delete_object)(void *,uint64_t)=(void *)table[208];
 object_attributes attr={.size=sizeof(attr),.execution=1,.synchronization=1,.parent=device};
 const int32_t error=(int32_t)0xc000003eu,invalid=(int32_t)0xc000000du;
 if(collection(globals,&attr,&main_collection)||collection(globals,&attr,&second_collection)||
    !main_collection||!second_collection||count(globals,main_collection))return error;
 attr.parent=main_collection;
 attr.context=&type;attr.cleanup=(uintptr_t)on_cleanup;attr.destroy=(uintptr_t)on_destroy;
 if(create(globals,&attr,&first_object)||create(globals,&attr,&second_object)||
    !context(first_object)||!context(second_object))return error;
 context(first_object)[0]=0x24;context(second_object)[0]=0x70;
 if(append(globals,main_collection,first_object)||append(globals,main_collection,second_object)||
    append(globals,main_collection,first_object)||append(globals,main_collection,second_collection)||
    append(globals,second_collection,main_collection)!=invalid||append(globals,main_collection,main_collection)!=invalid||
    count(globals,main_collection)!=4||item(globals,main_collection,4)||
    first(globals,main_collection)!=first_object||last(globals,main_collection)!=second_collection)return error;
 delete_object(globals,first_object);
 if(events!=1||!context(first_object))return error;
 remove(globals,main_collection,first_object);
 if(events!=1||count(globals,main_collection)!=3||first(globals,main_collection)!=second_object||
    item(globals,main_collection,1)!=first_object)return error;
 remove_at(globals,main_collection,1);
 if(events!=12||context(first_object)||count(globals,main_collection)!=2||
    append(globals,main_collection,first_object)!=invalid)return error;
 driver->major_function[14]=(uintptr_t)dispatch;
 return 0;
}
static void unload(uint64_t handle){
 unsigned (*count)(void *,uint64_t)=(void *)table[14];
 if(handle==owner&&!context(second_object)&&!count(globals,main_collection)&&!count(globals,second_collection))
  DbgPrintEx(77,0,"COLLECTION events=%u\n",events);
}
int32_t DriverEntry(wdm1413_driver_object *object,wdm1413_unicode_string *registry){
 if(WdfVersionBind(object,registry,&info,&globals)||!globals||!table)return (int32_t)0xc000003eu;
 driver=object;
 const config cfg={sizeof(cfg),(uintptr_t)add,(uintptr_t)unload,0,0x444b4d44};
 return ((int32_t (*)(void *,wdm1413_driver_object *,const wdm1413_unicode_string *,const void *,const config *,uint64_t *))table[116])(globals,object,registry,0,&cfg,&owner);
}
void *volatile relocation_anchor=(void*)DriverEntry;
