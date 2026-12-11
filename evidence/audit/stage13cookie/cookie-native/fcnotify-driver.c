#include <stdint.h>
#include <stddef.h>
#include <engine/windows/wdm1413.h>
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,int8_t);
uintptr_t __security_cookie=UINT64_C(0x2b992ddfa232);
struct load_config64 {
 uint32_t size;
 uint8_t reserved[84];
 const uintptr_t *cookie;
};
_Static_assert(offsetof(struct load_config64,cookie)==88,"PE32+ cookie field");
const struct load_config64 _load_config_used={sizeof(_load_config_used),{0},&__security_cookie};
__attribute__((no_stack_protector))
void __security_check_cookie(uintptr_t observed){
 if(observed!=__security_cookie)__builtin_trap();
}
static __attribute__((noinline)) void copy_value(volatile uint32_t *target,uint32_t value){*target=value;}
static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *irp){
 (void)device;
 volatile uint32_t scratch[8];
 copy_value(scratch,(uint32_t)__security_cookie);
 uint32_t *result=(void *)(uintptr_t)irp->system_buffer;
 *result=scratch[0];
 irp->io_status.result.status=0;
 irp->io_status.information=4;
 IofCompleteRequest(irp,0);
 return 0;
}
int32_t DriverEntry(wdm1413_driver_object *driver,wdm1413_unicode_string *path){
 (void)path;
 if(!__security_cookie||__security_cookie==UINT64_C(0x2b992ddfa232)||
    __security_cookie>UINT64_C(0x0000ffffffffffff))return (int32_t)0xc000003eu;
 driver->major_function[14]=(uintptr_t)dispatch;
 return 0;
}
void *volatile relocation_anchor=(void*)DriverEntry;
