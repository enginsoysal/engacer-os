#include <stdint.h>
#include <engine/windows/wdm1413.h>
#include <engine/windows8.h>
#include <engine/windows/usb_interface1413.h>
typedef struct {uint32_t size;const uint16_t *name;uint32_t major,minor,build,count;const void *const **table;void *module;} bind_info;
typedef struct {uint32_t size;uintptr_t add,unload;uint32_t flags,tag;} config;
typedef struct {uint32_t size;uintptr_t callbacks[17];} pnp_callbacks;
__declspec(dllimport) int32_t WdfVersionBind(wdm1413_driver_object *,const wdm1413_unicode_string *,const bind_info *,void **);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,int8_t);
__declspec(dllimport) int32_t DbgPrintEx(unsigned,unsigned,const char *,...);
static const void *const *table;
static void *globals;
static const bind_info info={sizeof(info),L"KmdfLibrary",1,15,0,444,&table,0};
static wdm1413_driver_object *driver;
static uint64_t owner,device,resource;
static unsigned events,mode;
static unsigned active_usb(void){
 register uint64_t fourth __asm__("r10")=0,fifth __asm__("r8")=0;
 uint64_t op=W8_SYS_USB_INTERFACE1413;
 __asm__ volatile("int $0x80":"+a"(op):"D"((uint64_t)W8_USB_INTERFACE_CURRENT1413),"S"(0ull),"d"(0ull),
                  "r"(fourth),"r"(fifth):"memory","rcx","r11");
 if((int64_t)op<=0)return 0;
 uint64_t session=op;
 uint32_t state=99;
 op=W8_SYS_USB_INTERFACE1413;
 fourth=sizeof(state);
 __asm__ volatile("int $0x80":"+a"(op):"D"((uint64_t)W8_USB_INTERFACE_LINK_STATE1413),"S"(session),"d"((uintptr_t)&state),
                  "r"(fourth),"r"(fifth):"memory","rcx","r11");
 return !op&&state==W8_USB_LINK_ACTIVE1413;
}
static int32_t prepare(uint64_t image,uint64_t raw,uint64_t translated){
 unsigned (*count)(void *,uint64_t)=(void *)table[304];
 const void *(*descriptor)(void *,uint64_t,unsigned)=(void *)table[305];
 if(image!=device||!raw||!translated||raw==translated||!active_usb()||
    count(globals,raw)||count(globals,translated)||descriptor(globals,translated,0))return (int32_t)0xc000003eu;
 resource=translated;
 events=1;
 return mode==1?(int32_t)0xc0000194u:0;
}
static int32_t d0(uint64_t image,unsigned prev){
 if(image!=device||prev!=5||!active_usb())return (int32_t)0xc000003eu;
 events=events*10+2;
 return mode==2?(int32_t)0xc0000182u:0;
}
static int32_t managed(uint64_t image){
 if(image!=device)return (int32_t)0xc000003eu;
 events=events*10+3;
 return 0;
}
static int32_t suspend_io(uint64_t image){
 if(image!=device)return (int32_t)0xc000003eu;
 events=events*10+5;
 return 0;
}
static int32_t d0_exit(uint64_t image,unsigned target){
 if(image!=device||target!=5)return (int32_t)0xc000003eu;
 events=events*10+6;
 return 0;
}
static int32_t release(uint64_t image,uint64_t list){
 if(image!=device||list!=resource)return (int32_t)0xc000003eu;
 events=events*10+7;
 return 0;
}
static void cleanup(uint64_t image){if(image==device)events=events*10+8;}
static int32_t dispatch(wdm1413_device_object *wdm,wdm1413_irp *irp){
 (void)wdm;
 int32_t status=(int32_t)0xc000003eu;
 if(events==123){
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
 pnp_callbacks callbacks={.size=sizeof(callbacks),
   .callbacks={[0]=(uintptr_t)d0,[2]=(uintptr_t)d0_exit,[4]=(uintptr_t)prepare,
               [5]=(uintptr_t)release,[6]=(uintptr_t)cleanup,[8]=(uintptr_t)managed,
               [9]=(uintptr_t)suspend_io}};
 if(mode==3)callbacks.callbacks[4]=1;
 ((void (*)(void *,uint64_t,const pnp_callbacks *))table[55])(globals,init,&callbacks);
 int32_t status=((int32_t (*)(void *,uint64_t *,const void *,uint64_t *))table[75])(globals,&init,0,&device);
 driver->major_function[14]=(uintptr_t)dispatch;
 return status;
}
static void unload(uint64_t handle){
 if(handle==owner)DbgPrintEx(77,0,"PNP mode=%u events=%u\n",mode,events);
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
void *memcpy(void *target,const void *source,uint64_t size){
 volatile uint8_t *out=target;
 const volatile uint8_t *in=source;
 while(size--)*out++=*in++;
 return target;
}
