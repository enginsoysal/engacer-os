#include <engine/windows/wdm1413.h>
typedef struct {
    uint32_t size,tag,bytes,error_bytes;
    uint64_t append_value;
    uint8_t append_set;
    uint32_t identifier_bytes;
    char identifier[16];
    uint32_t timestamp,precise;
} create_params;

__declspec(dllimport) void WppAutoLogStart(void *,wdm1413_driver_object *,const wdm1413_unicode_string *);
__declspec(dllimport) int32_t WppAutoLogTrace(uint64_t,uint8_t,uint32_t,const void *,unsigned,...);
__declspec(dllimport) int32_t imp_WppRecorderLogCreate(const void *,const create_params *,uint64_t *);
__declspec(dllimport) void imp_WppRecorderLogDelete(const void *,uint64_t);
__declspec(dllimport) void imp_WppRecorderReplay(const void *,uint64_t,uint32_t,uint8_t);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
__declspec(dllimport) unsigned DbgPrintEx(unsigned,unsigned,const char *,...);

static uint64_t control[10];
static const uint8_t guid[16]={0x3f,0x27,0xd1,0x52,0xa9};
static const uint32_t payload=0x89abcdefu;

static unsigned verify(void){
    create_params settings={.size=sizeof(settings),.bytes=256,.error_bytes=96,
        .identifier_bytes=16,.identifier="Audit",.timestamp=1,.precise=2};
    uint64_t log=0,stale=0;
    if(imp_WppRecorderLogCreate(control,&settings,&log)||!log||log==control[8])return 1;
    for(unsigned i=1;i<=3;++i)
        if(WppAutoLogTrace(log,4,0x80,guid,0x2100+i,&payload,(size_t)4,(void *)0))return 2;
    if(WppAutoLogTrace(log,2,0x80,guid,0x4101,&payload,(size_t)4,(void *)0))return 3;
    imp_WppRecorderReplay(control,0x78611287u,0x40000000u,0);
    imp_WppRecorderLogDelete(control,log);
    if(WppAutoLogTrace(log,4,0x80,guid,0x5001,(void *)0)!=(int32_t)0xc0000001u)return 4;
    if(imp_WppRecorderLogCreate(control,&settings,&stale)||!stale||stale==log)return 5;
    imp_WppRecorderLogDelete(control,stale);
    imp_WppRecorderReplay(control,0x78611288u,0x40000000u,0);
    return 0;
}
static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request){
    (void)device;
    unsigned result=verify();
    DbgPrintEx(0,0,"WPP_CUSTOM_VERIFY %u\n",result);
    if(!result){
        *(uint32_t *)(uintptr_t)request->system_buffer^=0x5aa5fe23u;
        request->io_status.information=4;
    }
    int32_t status=result?(int32_t)0xc000003eu:0;
    request->io_status.result.status=status;
    IofCompleteRequest(request,0);
    return status;
}

int32_t DriverEntry(wdm1413_driver_object *driver,const wdm1413_unicode_string *path){
    WppAutoLogStart(control,driver,path);
    driver->major_function[14]=(uintptr_t)dispatch;
    return 0;
}
void *volatile relocation_anchor=(void *)DriverEntry;
