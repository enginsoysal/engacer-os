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
typedef struct { uint32_t size; uintptr_t add,unload; uint32_t flags,tag; } config;
typedef struct {
 const uint8_t *type;
 uint32_t size;
 int32_t (*notify)(const binding *,void *);
} interface;
IMPORT int32_t WdfLdrQueryInterface(interface *);
IMPORT int32_t WdfVersionBind(wdm1413_driver_object *,const wdm1413_unicode_string *,const binding *,void **);
IMPORT int32_t WdfVersionUnbind(const wdm1413_unicode_string *,const binding *,void *);
static const uint8_t type[16]={0xc5,0x3f,0xd8,0x91,0x6f,0x3d,0x6d,0x4e,
                               0xb6,0x9e,0x0e,0xa2,0x6c,0xd3,0x82,0xe7};
static const uint8_t unknown[16]={0xc4};
static const void *const *functions;
static void *globals;
static const binding info={sizeof(info),L"KmdfLibrary",1,15,0,444,&functions,0};
static int32_t add(uint64_t drv,uint64_t dev){return drv&&dev?1:0;}
int32_t DriverEntry(wdm1413_driver_object *driver,wdm1413_unicode_string *path){
 const int32_t invalid=(int32_t)0xc000000du, error=(int32_t)0xc000003eu;
 interface query={unknown,sizeof(query),0};
 if(WdfLdrQueryInterface(&query)!=(int32_t)0xc00002b9u||query.notify)return error;
 query.type=type;
 query.size--;
 if(WdfLdrQueryInterface(&query)!=invalid||query.notify)return error;
 query.size++;
 if(WdfLdrQueryInterface(&query)||!query.notify||query.notify(&info,0)!=invalid)return error;
 uint16_t text[192];
 if(!path->length||path->length>=sizeof(text)||path->length%2)return error;
 const uint16_t *source=(void *)(uintptr_t)path->buffer;
 for(unsigned i=0;i<path->length/2;i++)text[i]=source[i];
 text[path->length/2]=0;
 const uint16_t suffix[]=L"FeatureNotify";
 unsigned end=path->length/2;
 if(end<sizeof(suffix)/2)return error;
 for(unsigned i=0;i<sizeof(suffix)/2-1;i++)
  if(text[end-(sizeof(suffix)/2-1)+i]!=suffix[i])return error;
 wdm1413_unicode_string copy=*path;
 copy.buffer=(uintptr_t)text;
 copy.maximum_length=sizeof(text);
 wdm1413_unicode_string bad=copy;
 bad.buffer=1;
 if(WdfVersionBind(driver,&bad,&info,&globals)!=invalid||globals||functions)return error;
 text[0]^=1;
 if(WdfVersionBind(driver,&copy,&info,&globals)!=invalid||globals||functions)return error;
 text[0]^=1;
 if(WdfVersionBind(driver,&copy,&info,&globals)||!functions||!globals)return error;
 config init={.size=sizeof(init),.add=(uintptr_t)add};
 uint64_t handle=0;
 int32_t (*create)(void *,void *,void *,void *,const config *,uint64_t *)=(void *)functions[116];
 if(create(globals,driver,&copy,0,&init,&handle)||!handle)return error;
 if(WdfVersionUnbind(&copy,&info,globals)!=invalid)return error;
 if(query.notify(&info,(void *)(uintptr_t)1)!=invalid)return error;
 void *old=globals;
 if(query.notify(&info,globals)||WdfVersionUnbind(&copy,&info,globals)||globals||functions)return error;
 if(query.notify(&info,old)!=invalid)return error;
 return (int32_t)0xc0000194u;
}
void *volatile relocation_anchor=(void*)DriverEntry;
