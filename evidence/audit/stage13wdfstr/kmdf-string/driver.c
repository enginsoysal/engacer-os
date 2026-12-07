#include <stdint.h>
#include <engine/windows/wdm1413.h>
typedef struct {uint32_t size;const uint16_t *name;uint32_t major,minor,build,count;const void *const **table;void *module;} bind_info;
typedef struct {uint32_t size;uintptr_t add,unload;uint32_t flags,tag;} config;
typedef struct context_type {
 uint32_t size;const char *name;uint64_t bytes;const struct context_type *unique;uintptr_t get_unique;
} context_type;
typedef struct {uint32_t size;uintptr_t cleanup,destroy;uint32_t execution,synchronization;
                uint64_t parent,override;const context_type *context;} object_attributes;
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
static const context_type type={sizeof(type),"RegistryDevice",16,&type,0};
static unsigned text_is(uint64_t object,const uint16_t *wanted,unsigned units){
 wdm1413_unicode_string got={0};
 ((void (*)(void *,uint64_t,wdm1413_unicode_string *))table[309])(globals,object,&got);
 if(got.length!=units*2||got.maximum_length<got.length+2||!got.buffer)return 0;
 const uint16_t *s=(const void *)(uintptr_t)got.buffer;
 for(unsigned i=0;i<units;i++)if(s[i]!=wanted[i])return 0;
 return s[units]==0;
}
static unsigned test_strings(uint64_t key){
 int32_t (*create_collection)(void *,const object_attributes *,uint64_t *)=(void *)table[13];
 int32_t (*query_multi)(void *,uint64_t,const wdm1413_unicode_string *,const object_attributes *,uint64_t)=(void *)table[237];
 int32_t (*query_string)(void *,uint64_t,const wdm1413_unicode_string *,uint64_t)=(void *)table[239];
 int32_t (*create_string)(void *,const wdm1413_unicode_string *,const object_attributes *,uint64_t *)=(void *)table[308];
 uint64_t (*get_item)(void *,uint64_t,unsigned)=(void *)table[18];
 unsigned (*count)(void *,uint64_t)=(void *)table[14];
 void (*remove)(void *,uint64_t)=(void *)table[208];
 uint64_t collect=0,one=0;
 object_attributes attributes={.size=sizeof(attributes),.execution=1,.synchronization=1,.parent=device};
 if(create_collection(globals,&attributes,&collect))return 0;
 attributes.parent=collect;
 const wdm1413_unicode_string multi={.length=14,.maximum_length=16,.buffer=(uintptr_t)L"Strings"};
 const wdm1413_unicode_string single={.length=12,.maximum_length=14,.buffer=(uintptr_t)L"Single"};
 const wdm1413_unicode_string malformed={.length=18,.maximum_length=20,.buffer=(uintptr_t)L"Malformed"};
 if(query_multi(globals,key,&multi,&attributes,collect)||count(globals,collect)!=2||
    !text_is(get_item(globals,collect,0),L"one",3)||!text_is(get_item(globals,collect,1),L"two",3)||
    query_multi(globals,key,&malformed,&attributes,collect)!=(int32_t)0xc000003eu||
    count(globals,collect)!=2||!text_is(get_item(globals,collect,1),L"two",3)||
    create_string(globals,0,&attributes,&one)||query_string(globals,key,&single,one)||
    !text_is(one,L"three",5)||
    query_string(globals,key,&multi,one)!=(int32_t)0xc0000024u||!text_is(one,L"three",5))return 0;
 remove(globals,collect);
 return !count(globals,collect)&&!text_is(one,L"three",5);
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
 const object_attributes attributes={.size=sizeof(attributes),.execution=1,.synchronization=1,.context=&type};
 if(((int32_t (*)(void *,uint64_t *,const void *,uint64_t *))table[75])(globals,&init,&attributes,&device))return error;
 const uint8_t *ctx=((const uint8_t *(*)(void *,uint64_t,const context_type *))table[202])(globals,device,&type);
 uint64_t (*reverse)(void *,const void *)=(void *)table[204];
 if(!ctx||reverse(globals,ctx)!=device||reverse(globals,ctx+1)||reverse(globals,0))return error;
 uint64_t reopened=0;
 if(((int32_t (*)(void *,uint64_t,unsigned,unsigned,void *,uint64_t *))table[48])(globals,device,1,0x1f0000u,0,&reopened)||
    !reopened||reopened==key||query(reopened,test_number,10,&untouched)||untouched!=value||!test_strings(reopened))return error;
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
