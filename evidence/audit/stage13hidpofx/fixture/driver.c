#include <engine/windows/wdm1413.h>
#include <engine/windows8.h>
#include <engine/windows/usb_interface1413.h>

typedef void (*completion)(wdm1413_device_object *,uint8_t,uint32_t,void *,wdm1413_io_status *);
typedef struct {
    uint32_t version,components;
    void *component_callbacks[3];
    void (*required)(void *),(*not_required)(void *);
    void *control,*context;
    uint8_t id[16];
    uint32_t idle_count,deepest_wake;
    const uint64_t *idle_states;
} descriptor;

__declspec(dllimport) wdm1413_device_object *IoGetLowerDeviceObject(wdm1413_device_object *);
__declspec(dllimport) void ObfDereferenceObject(const void *);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
__declspec(dllimport) int32_t PoRequestPowerIrp(wdm1413_device_object *,uint8_t,uint32_t,completion,void *,wdm1413_irp **);
__declspec(dllimport) int32_t PoFxRegisterDevice(wdm1413_device_object *,const descriptor *,uint64_t *);
__declspec(dllimport) void PoFxStartDevicePowerManagement(uint64_t);
__declspec(dllimport) void PoFxActivateComponent(uint64_t,unsigned,unsigned);
__declspec(dllimport) void PoFxIdleComponent(uint64_t,unsigned,unsigned);
__declspec(dllimport) void PoFxSetDeviceIdleTimeout(uint64_t,uint64_t);
__declspec(dllimport) void PoFxCompleteDevicePowerNotRequired(uint64_t);
__declspec(dllimport) void PoFxReportDevicePoweredOn(uint64_t);
__declspec(dllimport) void PoFxUnregisterDevice(uint64_t);
__declspec(dllimport) void KeInitializeEvent(void *,unsigned,uint8_t);
__declspec(dllimport) int32_t KeSetEvent(void *,int32_t,uint8_t);
__declspec(dllimport) int32_t KeWaitForSingleObject(void *,unsigned,int8_t,uint8_t,const int64_t *);
__declspec(dllimport) void KeQuerySystemTimePrecise(uint64_t *);
__declspec(dllimport) unsigned DbgPrintEx(unsigned,unsigned,const char *,...);

static uint64_t done[4],handle,idle_began;
static unsigned completed,phase_error;
static wdm1413_device_object *pdo;

static int64_t usb(unsigned op,uint64_t session,void *output,unsigned size) {
    register uint64_t length __asm__("r10")=size;
    register uint64_t extra __asm__("r8")=0;
    uint64_t call=W8_SYS_USB_INTERFACE1413;
    __asm__ volatile("int $0x80":"+a"(call):"D"((uint64_t)op),"S"(session),
                     "d"((uintptr_t)output),"r"(length),"r"(extra):"memory","rcx","r11");
    return (int64_t)call;
}

static void powered(wdm1413_device_object *device,uint8_t minor,uint32_t power,
                    void *context,wdm1413_io_status *io) {
    (void)context;
    uint32_t link=99;
    int64_t session=usb(W8_USB_INTERFACE_CURRENT1413,0,0,0);
    if(session<=0||usb(W8_USB_INTERFACE_LINK_STATE1413,(uint64_t)session,&link,sizeof(link))||
       link!=(power==4?3u:0u)||device!=pdo||minor!=2||io->result.status)phase_error=1;
    if(power==4)PoFxCompleteDevicePowerNotRequired(handle);
    else PoFxReportDevicePoweredOn(handle);
    ++completed;
    KeSetEvent(done,0,0);
}

static void required(void *context) {
    if(PoRequestPowerIrp(pdo,2,1,powered,context,0)!=0x103){
        phase_error=1;
        KeSetEvent(done,0,0);
    }
}

static void not_required(void *context) {
    uint64_t now;
    KeQuerySystemTimePrecise(&now);
    if(now-idle_began<600000)phase_error=1;
    if(PoRequestPowerIrp(pdo,2,4,powered,context,0)!=0x103){
        phase_error=1;
        KeSetEvent(done,0,0);
    }
}

static unsigned verify(wdm1413_device_object *device) {
    static const uint64_t f0[3]={0,0,0};
    descriptor request={.version=1,.components=1,.required=required,.not_required=not_required,
                        .idle_count=1,.idle_states=f0};
    const int64_t wait=-15000000;
    pdo=IoGetLowerDeviceObject(device);
    if(!pdo)return 1;
    unsigned outcome=2;
    if(!PoFxRegisterDevice(pdo,&request,&handle)&&handle){
        KeInitializeEvent(done,1,0);
        PoFxSetDeviceIdleTimeout(handle,800000);
        PoFxActivateComponent(handle,0,2);
        PoFxStartDevicePowerManagement(handle);
        KeQuerySystemTimePrecise(&idle_began);
        PoFxIdleComponent(handle,0,2);
        outcome=3;
        if(!KeWaitForSingleObject(done,0,0,0,&wait)&&completed==1&&!phase_error){
            PoFxActivateComponent(handle,0,2);
            outcome=4;
            if(!KeWaitForSingleObject(done,0,0,0,&wait)&&completed==2&&!phase_error)outcome=0;
        }
        PoFxUnregisterDevice(handle);
    }
    ObfDereferenceObject(pdo);
    return outcome;
}

static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request) {
    unsigned result=verify(device);
    DbgPrintEx(0,0,"POFX_VERIFY %u\n",result);
    int32_t status=result?(int32_t)0xc000003eu:0;
    request->io_status.result.status=status;
    IofCompleteRequest(request,0);
    return status;
}

int32_t DriverEntry(wdm1413_driver_object *driver,const void *path) {
    (void)path;
    driver->major_function[14]=(uintptr_t)dispatch;
    return 0;
}
void *volatile relocation_anchor=(void *)DriverEntry;
