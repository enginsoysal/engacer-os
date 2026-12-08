#include <engine/windows/wdm1413.h>

typedef void (*power_complete)(wdm1413_device_object *,uint8_t,uint32_t,void *,wdm1413_io_status *);
__declspec(dllimport) wdm1413_device_object *IoGetLowerDeviceObject(wdm1413_device_object *);
__declspec(dllimport) intptr_t ObfDereferenceObject(const void *);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
__declspec(dllimport) int32_t PoRequestPowerIrp(wdm1413_device_object *,uint8_t,uint32_t,
                                                power_complete,void *,wdm1413_irp **);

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
                 !io->result.status && !io->information;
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
    return 0;
}
void *volatile relocation_anchor=(void *)DriverEntry;
