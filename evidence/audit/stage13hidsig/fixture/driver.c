#include <engine/windows/wdm1413.h>

typedef void (*power_complete)(wdm1413_device_object *,uint8_t,uint32_t,void *,wdm1413_io_status *);
__declspec(dllimport) wdm1413_device_object *IoGetLowerDeviceObject(wdm1413_device_object *);
__declspec(dllimport) intptr_t ObfDereferenceObject(const void *);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
__declspec(dllimport) int32_t PoRequestPowerIrp(wdm1413_device_object *,uint8_t,uint32_t,
                                                power_complete,void *,wdm1413_irp **);

typedef void (*dpc_callback)(void *,void *,void *,void *);
__declspec(dllimport) void KeInitializeDpc(void *,dpc_callback,void *);
__declspec(dllimport) void KeInitializeTimer(void *);
__declspec(dllimport) uint8_t KeSetTimer(void *,int64_t,const void *);
__declspec(dllimport) int32_t IofCallDriver(wdm1413_device_object *,wdm1413_irp *);

static uint64_t timer[8],dpc[8];
static unsigned dispatches,deferred;

static void finish(void *object,void *context,void *a,void *b) {
    (void)object; (void)a; (void)b;
    __atomic_store_n(&deferred,1,__ATOMIC_RELEASE);
    IofCompleteRequest(context,0);
}

static int32_t defer(wdm1413_device_object *device,wdm1413_irp *request,void *context) {
    (void)device; (void)context;
    KeInitializeTimer(timer);
    KeInitializeDpc(dpc,finish,request);
    KeSetTimer(timer,-500000,dpc);
    return (int32_t)0xc0000016u;
}

static int32_t power_dispatch(wdm1413_device_object *device,wdm1413_irp *request) {
    wdm1413_io_stack *current=(void *)(uintptr_t)request->current_stack;
    wdm1413_io_stack *next=current-1;
    wdm1413_device_object *pdo=IoGetLowerDeviceObject(device);
    if(!pdo||request->current_location!=2||current->major_function!=0x16||
       current->minor_function!=2||current->parameters.power.type!=1){
        request->io_status.result.status=(int32_t)0xc000003eu;
        IofCompleteRequest(request,0);
        return (int32_t)0xc000003eu;
    }
    ++dispatches;
    next->major_function=current->major_function;
    next->minor_function=current->minor_function;
    next->parameters.power.type=current->parameters.power.type;
    next->parameters.power.state=current->parameters.power.state;
    unsigned postpone=current->parameters.power.state==4;
    if(postpone){
        next->completion_routine=(uintptr_t)defer;
        next->control=0xc0;
    }
    int32_t status=IofCallDriver(pdo,request);
    ObfDereferenceObject(pdo);
    return postpone?0x103:status;
}

typedef struct {
    wdm1413_device_object *device;
    uint32_t power;
    unsigned calls, valid;
} completion_state;

static void completed(wdm1413_device_object *device,uint8_t minor,uint32_t power,
                      void *context,wdm1413_io_status *io) {
    completion_state *state=context;
    ++state->calls;
    state->valid=device==state->device && minor==2 && power==state->power &&
                 !io->result.status && !io->information && dispatches==1 &&
                 __atomic_load_n(&deferred,__ATOMIC_ACQUIRE)==(power==4);
}

static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request) {
    unsigned power=*(const uint32_t *)(uintptr_t)request->system_buffer;
    wdm1413_device_object *pdo=IoGetLowerDeviceObject(device);
    int32_t status=(int32_t)0xc000003eu;
    if(pdo) {
        completion_state receipt={pdo,power,0,0};
        unsigned minor=power?2:1;
        int32_t expected=power==0?(int32_t)0xc00000f0u:power==2?(int32_t)0xc00000bbu:0x103;
        int32_t issued=PoRequestPowerIrp(pdo,(uint8_t)minor,power,completed,&receipt,0);
        if(issued==expected && (expected==0x103?
            receipt.calls==1 && receipt.valid:!receipt.calls))status=0;
        ObfDereferenceObject(pdo);
    }
    request->io_status.result.status=status;
    IofCompleteRequest(request,0);
    return status;
}

int32_t DriverEntry(wdm1413_driver_object *driver,const void *path) {
    (void)path;
    driver->major_function[14]=(uintptr_t)dispatch;
    driver->major_function[0x16]=(uintptr_t)power_dispatch;
    return 0;
}
void *volatile relocation_anchor=(void *)DriverEntry;
