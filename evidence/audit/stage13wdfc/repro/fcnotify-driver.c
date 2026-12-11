#include <stdint.h>
#include <engine/windows/wdm1413.h>
#define IMPORT __declspec(dllimport)
typedef struct {
 uint32_t size;
 const uint16_t *component;
 uint32_t major,minor,build,count;
 const void *const **table;
 void *module;
} binding;
typedef struct {
 uint32_t size;
 const uint16_t *name;
 uint32_t major,minor,build;
 void **table;
 uint32_t count;
 void *context;
 uintptr_t client_bind,client_unbind;
 uint64_t module;
} class_client;
typedef struct {
 uint32_t size,major,minor,build;
 int32_t (*initialize)(void);
 void (*deinitialize)(void);
 int32_t (*bind)(class_client *,void **);
 void (*unbind)(class_client *,void *);
} class_provider;
IMPORT int32_t WdfRegisterClassLibrary(const class_provider *,const wdm1413_unicode_string *,const wdm1413_unicode_string *);
IMPORT int32_t WdfVersionBindClass(const binding *,void *,class_client *);
IMPORT void WdfVersionUnbindClass(const binding *,void *,class_client *);
IMPORT int32_t WdfVersionBind(wdm1413_driver_object *,const wdm1413_unicode_string *,const binding *,void **);
IMPORT int32_t WdfVersionUnbind(const wdm1413_unicode_string *,const binding *,void *);
static const void *const *functions;
static void *globals;
static const binding info={sizeof(info),L"KmdfLibrary",1,15,0,444,&functions,0};
static const uint16_t name[]=L"PrivateCounter";
static const uint16_t object[]=L"\\Device\\PrivateCounter";
static void *slots[1];
static class_client client={.size=sizeof(client),.name=name,.major=1,.minor=2,.table=slots,.count=1};
static unsigned events,allow;
static int32_t init_class(void){events+=1;return 0;}
static void deinit_class(void){events+=1000;}
static unsigned add(unsigned argument){return argument+events;}
static int32_t bind_client(class_client *target,void **result){
 if(target!=&client||*result!=globals)return (int32_t)0xc000000du;
 events+=10;
 target->table[0]=allow?(void *)add:(void *)(uintptr_t)1;
 return 0;
}
static void unbind_client(class_client *target,void *context){if(target==&client&&context==globals)events+=100;}
static const class_provider provider={sizeof(provider),1,2,0,init_class,deinit_class,bind_client,unbind_client};
int32_t DriverEntry(wdm1413_driver_object *driver,wdm1413_unicode_string *path){
 const int32_t invalid=(int32_t)0xc000000du,error=(int32_t)0xc000003eu;
 const wdm1413_unicode_string src={sizeof(name)-2,sizeof(name),0,(uintptr_t)name};
 const wdm1413_unicode_string obj={sizeof(object)-2,sizeof(object),0,(uintptr_t)object};
 if(WdfVersionBind(driver,path,&info,&globals)||!globals)return error;
 if(WdfVersionBindClass(&info,globals,&client)!=(int32_t)0xc0000034u||slots[0])return error;
 if(WdfRegisterClassLibrary(&provider,&src,&obj)||events!=1||
    WdfRegisterClassLibrary(&provider,&src,&obj)!=invalid)return error;
 client.minor=3;
 if(WdfVersionBindClass(&info,globals,&client)!=(int32_t)0xc0000059u||events!=1)return error;
 client.minor=2;
 if(WdfVersionBindClass(&info,globals,&client)!=invalid||client.module||slots[0]||events!=111)return error;
 allow=1;
 if(WdfVersionBindClass(&info,globals,&client)||!client.module||!slots[0])return error;
 unsigned (*call)(unsigned)=(void *)slots[0];
 if(call(0x87549fd3u)!=0x87549fd3u+121||WdfVersionBindClass(&info,globals,&client)!=invalid)return error;
 WdfVersionUnbindClass(&info,(void *)(uintptr_t)1,&client);
 if(!client.module||!slots[0]||events!=121)return error;
 WdfVersionUnbindClass(&info,globals,&client);
 WdfVersionUnbindClass(&info,globals,&client);
 if(client.module||slots[0]||events!=221)return error;
 if(WdfVersionBindClass(&info,globals,&client)||events!=231||
    WdfVersionUnbind(path,&info,globals)||events!=1331||client.module||slots[0]||globals||functions)return error;
 return (int32_t)0xc0000194u;
}
void *volatile relocation_anchor=(void*)DriverEntry;
