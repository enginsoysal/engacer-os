#include <engine/windows/wdm1413.h>

__declspec(dllimport) int32_t ZwQuerySystemInformation(unsigned,void *,uint32_t,uint32_t *);
__declspec(dllimport) uint8_t PsGetVersion(uint32_t *,uint32_t *,uint32_t *,wdm1413_unicode_string *);
__declspec(dllimport) int32_t RtlGetVersion(void *);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
__declspec(dllimport) unsigned DbgPrintEx(unsigned,unsigned,const char *,...);

__declspec(dllimport) int32_t IoQueryFullDriverPath(wdm1413_driver_object *,wdm1413_unicode_string *);
__declspec(dllimport) int32_t RtlUnicodeStringToAnsiString(wdm1413_unicode_string *,const wdm1413_unicode_string *,uint8_t);
__declspec(dllimport) void RtlInitAnsiString(wdm1413_unicode_string *,const char *);
__declspec(dllimport) void RtlFreeAnsiString(wdm1413_unicode_string *);
__declspec(dllimport) void RtlFreeUnicodeString(wdm1413_unicode_string *);

typedef struct {
    uint64_t section,mapped_base,image_base;
    uint32_t image_size,flags;
    uint16_t load_order,init_order,load_count,name_offset;
    char path[256];
} record;
static wdm1413_driver_object *object;

static unsigned verify(void){
    struct {uint32_t count;record first;} list;
    uint32_t needed=0;
    if(ZwQuerySystemInformation(11,0,0,&needed)!=(int32_t)0xc0000004u||
       needed!=sizeof(list))return 1;
    if(ZwQuerySystemInformation(11,&list,sizeof(list),&needed)||list.count!=1||
       list.first.image_base!=object->driver_start||list.first.image_size!=object->driver_size||
       list.first.name_offset>sizeof(list.first.path)-12)return 2;
    static const char name[]="fixture.sys";
    for(unsigned i=0;i<sizeof(name);i++)
        if(list.first.path[list.first.name_offset+i]!=name[i])return 3;
    if(ZwQuerySystemInformation(99,&list,sizeof(list),&needed)!=(int32_t)0xc0000003u)return 4;
    uint32_t info[69];
    info[0]=sizeof(info);
    uint32_t major=0,minor=0,build=0;
    if(RtlGetVersion(info)||PsGetVersion(&major,&minor,&build,0)||
       major!=info[1]||minor!=info[2]||build!=info[3]||!major)return 5;
    wdm1413_unicode_string path,ansi={0},expected;
    if(IoQueryFullDriverPath(object,&path)||!path.buffer||!path.length)return 6;
    if(RtlUnicodeStringToAnsiString(&ansi,&path,1))return 7;
    RtlInitAnsiString(&expected,list.first.path);
    if(ansi.length!=expected.length||ansi.maximum_length!=ansi.length+1)return 8;
    const char *actual=(const void *)(uintptr_t)ansi.buffer;
    for(unsigned i=0;i<=ansi.length;i++)if(actual[i]!=list.first.path[i])return 9;
    RtlFreeAnsiString(&ansi);
    RtlFreeUnicodeString(&path);
    if(ansi.buffer||ansi.length||ansi.maximum_length||path.buffer)return 10;
    return 0;
}

static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request){
    (void)device;
    unsigned result=verify();
    DbgPrintEx(0,0,"DRIVER_PATH_VERIFY %u\n",result);
    if(!result){
        *(uint32_t *)(uintptr_t)request->system_buffer^=0x5aa5fe23u;
        request->io_status.information=4;
    }
    int32_t status=result?(int32_t)0xc000003eu:0;
    request->io_status.result.status=status;
    IofCompleteRequest(request,0);
    return status;
}

int32_t DriverEntry(wdm1413_driver_object *driver,const void *path){
    (void)path;
    object=driver;
    driver->major_function[14]=(uintptr_t)dispatch;
    return 0;
}
void *volatile relocation_anchor=(void *)DriverEntry;
