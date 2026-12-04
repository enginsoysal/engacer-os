/* Bounded WDM ABI fixture for an app-private buffered request. */
#include <engine/windows/wdm1413.h>
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,int8_t);
#ifdef UNSUPPORTED_DRIVER_IMPORT1413
__declspec(dllimport) int8_t ExGetPreviousMode(void);
#endif

static int32_t control(wdm1413_device_object *device,wdm1413_irp *request){
    const wdm1413_io_stack *stack=(const void *)(uintptr_t)request->current_stack;
    uint32_t *buffer=(void *)(uintptr_t)request->system_buffer;
    int32_t status=(int32_t)0xc000000du;
    if(device->device_type==0x8000&&stack->major_function==14&&
       stack->parameters.device_control.code==0x80002000u&&
       stack->parameters.device_control.input_length==4&&stack->parameters.device_control.output_length==4){
        *buffer=*buffer*2+1;
        request->io_status.information=4;
        status=0;
    }
    request->io_status.result.status=status;
    IofCompleteRequest(request,0);
    return status;
}
static void unload(wdm1413_driver_object *driver){driver->major_function[14]=0;}
static void (*volatile relocate_fixture)(wdm1413_driver_object *)=unload;

int32_t DriverEntry(wdm1413_driver_object *driver,wdm1413_unicode_string *registry){
#ifdef UNSUPPORTED_DRIVER_IMPORT1413
    if(ExGetPreviousMode()!=1)return (int32_t)0xc000000du;
#endif
    if(!registry||driver->size!=sizeof(*driver)||!driver->device_object)return (int32_t)0xc000000du;
    driver->major_function[14]=(uintptr_t)control;
    driver->driver_unload=(uintptr_t)relocate_fixture;
    return 0;
}
